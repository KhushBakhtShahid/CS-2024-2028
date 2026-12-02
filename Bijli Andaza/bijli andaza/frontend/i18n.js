// Bijli Andaza - page translation (English / Roman Urdu / اردو)
(function () {
  const D = {
    "Predict your next electricity bill": ["Apna agla bijli ka bill maloom karein", "اپنے اگلے بجلی کے بل کا اندازہ لگائیں"],
    "Step 1: Past 3 Months' Bills & Units": ["Step 1: Pichle 3 mahino ke bill aur units", "مرحلہ 1: پچھلے 3 مہینوں کے بل اور یونٹس"],
    "Current Tariff (Rs/unit)": ["Maujooda tariff (Rs/unit)", "موجودہ ٹیرف (روپے/یونٹ)"],
    "Step 2: AC Usage (Each of the 3 Months)": ["Step 2: AC ka istemal (har 3 mahine ka)", "مرحلہ 2: اے سی کا استعمال (ہر 3 مہینوں کا)"],
    "How many ACs?": ["Kitne AC hain?", "کتنے اے سی ہیں؟"],
    "AC Temperature (°C)": ["AC ka temperature (°C)", "اے سی کا درجہ حرارت (°C)"],
    "AC Hours per Day in Each Month": ["Har mahine mein AC rozana kitne ghante", "ہر مہینے میں روزانہ اے سی کے گھنٹے"],
    "Step 3: Heavy Appliances & Per-Month Usage": ["Step 3: Bhari appliances aur mahana istemal", "مرحلہ 3: بھاری آلات اور ماہانہ استعمال"],
    "Water Pump Hours/Day by Month": ["Mahine ke hisab se water pump ke ghante/din", "مہینے کے لحاظ سے واٹر پمپ کے گھنٹے/دن"],
    "Washing Machine Hours/Week by Month": ["Mahine ke hisab se washing machine ke ghante/hafta", "مہینے کے لحاظ سے واشنگ مشین کے گھنٹے/ہفتہ"],
    "Your Custom Heavy Appliances (e.g., Iron, Heater, Geyser, Fridge, Oven)": ["Aap ki apni bhari appliances (jaise Iron, Heater, Geyser, Fridge, Oven)", "آپ کے اپنے بھاری آلات (مثلاً استری، ہیٹر، گیزر، فریج، اوون)"],
    "+ Add Appliance": ["+ Appliance shamil karein", "+ آلہ شامل کریں"],
    "Step 4: Load Shedding, Community Usage & Weather": ["Step 4: Load shedding, community istemal aur mausam", "مرحلہ 4: لوڈ شیڈنگ، کمیونٹی استعمال اور موسم"],
    "Daily Load Shedding Hours in Each Month": ["Har mahine rozana load shedding ke ghante", "ہر مہینے میں روزانہ لوڈ شیڈنگ کے گھنٹے"],
    "Community Usage & Events (Select All That Apply & Choose Months)": ["Community istemal aur events (jo lagu hon select karein aur mahine chunein)", "کمیونٹی استعمال اور تقریبات (جو لاگو ہوں منتخب کریں اور مہینے چنیں)"],
    "Wedding Season / Family Guests": ["Shadi ka season / mehman", "شادی کا سیزن / مہمان"],
    "Muharram / Community Gatherings": ["Muharram / community ke ijtimaat", "محرم / کمیونٹی اجتماعات"],
    "Transformer / Voltage Issue in Area": ["Ilaqe mein transformer / voltage ka masla", "علاقے میں ٹرانسفارمر / وولٹیج کا مسئلہ"],
    "Extra UPS / Generator / Inverter Charging": ["Extra UPS / generator / inverter charging", "اضافی یو پی ایس / جنریٹر / انورٹر چارجنگ"],
    "Other Community Usage": ["Dosra community istemal", "دیگر کمیونٹی استعمال"],
    "Expected Next Month Temperature (Auto-fetched for Lahore)": ["Agle mahine ka mutawaqqa temperature (Lahore ke liye khud-ba-khud)", "اگلے مہینے کا متوقع درجہ حرارت (لاہور کے لیے خودکار)"],
    "🔮 Predict My Next Bill": ["🔮 Mera agla bill maloom karein", "🔮 میرا اگلا بل معلوم کریں"],
    "Calculating...": ["Hisab ho raha hai...", "حساب ہو رہا ہے..."],
    "📈 Consumption Trend (Units)": ["📈 Istemal ka rujhan (Units)", "📈 استعمال کا رجحان (یونٹس)"],
    "Predicted Next Month": ["Agle mahine ka andaza", "اگلے مہینے کا اندازہ"],
    "Calculated using ML Model & Tariff Module": ["ML model aur tariff se hisab", "ایم ایل ماڈل اور ٹیرف سے حساب"],
    "Component": ["Cheez", "مد"],
    "Amount (Rs)": ["Raqam (Rs)", "رقم (روپے)"],
    "Base Energy Cost": ["Bunyadi bijli ki qeemat", "بنیادی بجلی کی قیمت"],
    "GST (17%)": ["GST (17%)", "جی ایس ٹی (17%)"],
    "Income Tax (10%)": ["Income tax (10%)", "انکم ٹیکس (10%)"],
    "Fixed & Meter Rent": ["Fixed aur meter kiraya", "فکسڈ اور میٹر کرایہ"],
    "Electricity Duty": ["Bijli ki duty", "بجلی کی ڈیوٹی"],
    "Total Estimated Bill": ["Kul andazan bill", "کل متوقع بل"],
    "💡 Personalised Tips (Gemini AI)": ["💡 Aap ke liye tips (Gemini AI)", "💡 آپ کے لیے مشورے (Gemini AI)"],
    "WhatsApp didn't open?": ["WhatsApp nahi khula?", "واٹس ایپ نہیں کھلا؟"],
    "Use WhatsApp Web instead": ["WhatsApp Web istemal karein", "واٹس ایپ ویب استعمال کریں"],
    "Estimate Again": ["Dobara andaza lagayein", "دوبارہ اندازہ لگائیں"],
    "💬 Share on WhatsApp": ["💬 WhatsApp par share karein", "💬 واٹس ایپ پر شیئر کریں"],
    "Remove": ["Hatayein", "ہٹائیں"],
    "Appliance Name": ["Appliance ka naam", "آلے کا نام"],
    "e.g., Iron, Geyser, Heater": ["jaise Iron, Geyser, Heater", "مثلاً استری، گیزر، ہیٹر"]
  };

  // Suffixes used in "Month N <suffix>" labels
  const S = {
    "Units (kWh) (oldest)": ["Units (kWh) (sab se purana)", "یونٹس (kWh) (سب سے پرانا)"],
    "Bill (Rs) (oldest)": ["Bill (Rs) (sab se purana)", "بل (روپے) (سب سے پرانا)"],
    "Units (kWh) (latest)": ["Units (kWh) (sab se naya)", "یونٹس (kWh) (سب سے نیا)"],
    "Bill (Rs) (latest)": ["Bill (Rs) (sab se naya)", "بل (روپے) (سب سے نیا)"],
    "Units (kWh)": ["Units (kWh)", "یونٹس (kWh)"],
    "Bill (Rs)": ["Bill (Rs)", "بل (روپے)"],
    "AC Hrs/day": ["AC ke ghante/din", "اے سی کے گھنٹے/دن"],
    "Pump Hrs/day": ["Pump ke ghante/din", "پمپ کے گھنٹے/دن"],
    "Washer Hrs/wk": ["Washing machine ke ghante/hafta", "واشنگ مشین کے گھنٹے/ہفتہ"],
    "Shedding Hrs/day": ["Load shedding ke ghante/din", "لوڈ شیڈنگ کے گھنٹے/دن"],
    "Hrs/day": ["ghante/din", "گھنٹے/دن"]
  };
  const MONTH = ["Mahina", "مہینہ"];

  // Western digits -> Urdu (Eastern Arabic-Indic) digits, with Urdu decimal/thousands marks
  const UD = "\u06F0\u06F1\u06F2\u06F3\u06F4\u06F5\u06F6\u06F7\u06F8\u06F9";
  function toUrduDigits(str) {
    return String(str)
      .replace(/(\d)\.(?=\d)/g, "$1\u066B")      // decimal point  ٫
      .replace(/(\d),(?=\d)/g, "$1\u066C")        // thousands sep  ٬
      .replace(/\d/g, d => UD[d])
      .replace(/\bRs\b/g, "\u0631\u0648\u067E\u06D2"); // Rs -> روپے
  }

  const norm = s => s.replace(/[\u2019\u2018]/g, "'").replace(/\s+/g, " ").trim();

  function translate(en, idx) {            // idx: 0 = Roman Urdu, 1 = Urdu
    const t = norm(en);
    if (D[t]) return D[t][idx];
    let m;
    if ((m = t.match(/^Month (\d)(?: (.+))?$/))) {
      const rest = m[2] ? (S[m[2]] ? S[m[2]][idx] : m[2]) : "";
      return MONTH[idx] + " " + m[1] + (rest ? " " + rest : "");
    }
    if ((m = t.match(/^Custom Appliance #(\d+)$/)))
      return (idx ? "اپنا آلہ #" : "Apni appliance #") + m[1];
    if ((m = t.match(/^([\d.,]+) Units$/)))
      return m[1] + (idx ? " یونٹس" : " Units");
    if ((m = t.match(/^Model: (.+) \| Error ±([\d.]+) units$/)))
      return (idx ? "ماڈل: " : "Model: ") + m[1] + " | " + (idx ? "غلطی ±" : "Ghalti ±") + m[2] + (idx ? " یونٹس" : " units");
    return null;
  }

  const originals = new WeakMap();
  let busy = false, lang = "English";

  function apply() {
    if (typeof document === "undefined") return;
    busy = true;
    const idx = lang === "Roman Urdu" ? 0 : lang === "اردو" ? 1 : -1;

    const walker = document.createTreeWalker(document.body, NodeFilter.SHOW_TEXT);
    let n;
    while ((n = walker.nextNode())) {
      const p = n.parentNode;
      if (!p || /^(SCRIPT|STYLE)$/.test(p.nodeName) || p.closest(".lang-toggle")) continue;
      const isTip = !!p.closest("#tipsList");
      if (!originals.has(n)) {
        if (!n.nodeValue.trim()) continue;
        originals.set(n, n.nodeValue);
      }
      const orig = originals.get(n);
      let out = orig;
      if (idx >= 0) {
        const tr = isTip ? null : translate(orig, idx);
        if (tr) out = orig.match(/^\s*/)[0] + tr + orig.match(/\s*$/)[0];
        if (idx === 1) out = toUrduDigits(out);   // Urdu mode: all numbers in Urdu digits
      }
      if (n.nodeValue !== out) n.nodeValue = out;
    }

    document.querySelectorAll("input[placeholder]").forEach(el => {
      if (!el.dataset.phEn) el.dataset.phEn = el.getAttribute("placeholder");
      const tr = idx >= 0 ? translate(el.dataset.phEn, idx) : null;
      el.setAttribute("placeholder", tr || el.dataset.phEn);
    });
    busy = false;
  }

  let queued = false;
  function schedule() {
    if (busy || queued) return;
    queued = true;
    requestAnimationFrame(() => { queued = false; apply(); });
  }

  if (typeof window !== "undefined") {
    window.applyLanguage = function (l) { lang = l; apply(); };
    window.toUrduDigits = toUrduDigits;
    window.i18nTranslate = translate;
  }

  if (typeof document !== "undefined") {
    document.addEventListener("DOMContentLoaded", () => {
      new MutationObserver(schedule).observe(document.body, { childList: true, subtree: true, characterData: true });
    });
  }
  if (typeof module !== "undefined") module.exports = { translate, toUrduDigits, D, S };
})();
