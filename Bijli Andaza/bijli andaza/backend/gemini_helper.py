import os, re

MODEL = os.getenv("GEMINI_MODEL", "gemini-2.5-flash")
_client = None
LAST_ERROR = None   # shown by /api/health so you can see why Gemini failed


def _get_key():
    key = os.getenv("GEMINI_API_KEY") or os.getenv("GOOGLE_API_KEY") or ""
    return key.strip().strip('"').strip("'")


def _get_client():
    """Create the Gemini client lazily so a missing key/package never crashes the app."""
    global _client
    if _client is None:
        from google import genai
        key = _get_key()
        if key.startswith("AQ."):
            # "AQ." keys are Vertex AI express-mode keys, not Gemini Developer API keys
            _client = genai.Client(vertexai=True, api_key=key)
        else:
            _client = genai.Client(api_key=key)   # normal "AIza..." keys
    return _client


def _num(x):
    """12.0 -> '12', 12.5 -> '12.5'"""
    try:
        x = float(x)
        return str(int(x)) if x == int(x) else f"{x:.1f}"
    except (TypeError, ValueError):
        return str(x)


# Ready-made Urdu / Roman Urdu wording for every tip the C++ module can produce.
# Used whenever Gemini is unavailable or answers in mixed English/Urdu.
_PATTERNS = [
    (re.compile(r"^Set AC to (\S+) degrees instead of (\S+)$"),
     {"اردو": "اے سی کو {1} ڈگری کے بجائے {0} ڈگری پر چلائیں",
      "Roman Urdu": "AC ko {1} degree ke bajaye {0} degree par chalayein"}),
    (re.compile(r"^Run AC less per day \((\S+) hrs vs (\S+) hrs\)$"),
     {"اردو": "اے سی روزانہ کم چلائیں ({1} گھنٹے کے بجائے {0} گھنٹے)",
      "Roman Urdu": "AC rozana kam chalayein ({1} ghante ke bajaye {0} ghante)"}),
    (re.compile(r"^Reduce water pump by (\S+) min/day$"),
     {"اردو": "واٹر پمپ روزانہ {0} منٹ کم چلائیں",
      "Roman Urdu": "Water pump rozana {0} minute kam chalayein"}),
    (re.compile(r"^Set fridge to (\S+?)C and clean coils$"),
     {"اردو": "فریج کو {0} ڈگری سینٹی گریڈ پر رکھیں اور کنڈلیاں صاف کریں",
      "Roman Urdu": "Fridge ko {0} degree Celsius par rakhein aur coils saaf karein"}),
]

_SAVE = {
    "اردو": "اس سے {u} یونٹس ({rs} روپے) کی بچت ہوگی",
    "Roman Urdu": "is se {u} units (Rs {rs}) ki bachat hogi",
    "English": "save {u} units (Rs {rs})",
}


def _tip_text(tip_en, language):
    if language in ("اردو", "Roman Urdu"):
        for rx, forms in _PATTERNS:
            m = rx.match(tip_en.strip())
            if m:
                return forms[language].format(*m.groups())
    return tip_en


def _fallback(tips, language="English"):
    save = _SAVE.get(language, _SAVE["English"])
    out = []
    for i, t in enumerate(tips, 1):
        line = save.format(u=_num(t["save_units"]), rs=_num(t["save_rs"]))
        out.append(f"{i}. {_tip_text(t['tip_en'], language)} — {line}")
    return out


_LATIN = re.compile(r"[A-Za-z]")


def _is_proper_urdu(lines, n):
    """Gemini answer is accepted only if it has the right number of tips and no English words."""
    return len(lines) == n and not any(_LATIN.search(l) for l in lines)


def _clean_lines(text, n):
    """Pull numbered/bulleted tips out of the reply, ignoring markdown noise."""
    lines = []
    for l in (text or "").replace("**", "").replace("__", "").split("\n"):
        l = l.strip()
        if not l:
            continue
        if l[:1].isdigit() or l.startswith(("-", "•", "*")):
            lines.append(l)
    if not lines:   # model ignored numbering: keep plain non-empty lines instead
        lines = [l.strip() for l in (text or "").split("\n") if l.strip()]
    return lines[:n]


def generate_tips(language, tips, predicted_units, predicted_bill):
    global LAST_ERROR
    tips_text = "\n".join(
        f"- {t['tip_en']} (saves {t['save_units']} units = Rs {t['save_rs']})" for t in tips)

    prompt = f"""You are an electricity bill advisor for a Pakistani household.

Predicted next month: {predicted_units} units = Rs {predicted_bill}

Actions with measured savings:
{tips_text}

IMPORTANT: You MUST write your response ONLY in {language}.
- If language is "اردو", write every word in Urdu script only (اے سی، فریج، واٹر پمپ، یونٹس، روپے). Do NOT use any English letters at all.
- If language is "Roman Urdu", write in Roman Urdu (Urdu words in English letters).
- If language is "English", write in English.

Write EXACTLY {len(tips)} short numbered tips, one per action above.
Each tip MUST include the units and rupees saved.
Do NOT add any extra text, headers, or explanations."""

    # Urdu and Roman Urdu: Gemini often mixes English words or changes numbers,
    # so these two languages always use the built-in, verified wording.
    if language in ("اردو", "Roman Urdu"):
        LAST_ERROR = None
        return _fallback(tips, language)

    if not _get_key():
        LAST_ERROR = "GEMINI_API_KEY not set"
        print(LAST_ERROR, "- using built-in tips")
        return _fallback(tips, language)

    # try the configured model first, then safe alternatives
    models = [MODEL] + [m for m in ("gemini-2.5-flash", "gemini-2.0-flash", "gemini-flash-latest") if m != MODEL]
    for m in models:
        try:
            response = _get_client().models.generate_content(model=m, contents=prompt)
            lines = _clean_lines(response.text, len(tips))
            if lines:
                LAST_ERROR = None
                return lines
        except Exception as e:
            LAST_ERROR = f"{m}: {e!r}"
            print("Gemini error:", LAST_ERROR)
    return _fallback(tips, language)
