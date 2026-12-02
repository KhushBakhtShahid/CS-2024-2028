import os, json, pickle, subprocess

BASE_DIR = os.path.dirname(os.path.abspath(__file__))

from dotenv import load_dotenv
load_dotenv(os.path.join(BASE_DIR, ".env"))   # works no matter where you run it from

import numpy as np
from flask import Flask, request, jsonify, send_from_directory
from flask_cors import CORS
import gemini_helper
from gemini_helper import generate_tips

FRONTEND_DIR = os.path.join(BASE_DIR, "..", "frontend")
app = Flask(__name__, static_folder=FRONTEND_DIR)
CORS(app)

# --- Load ML model ---
with open(os.path.join(BASE_DIR, "model.pkl"), "rb") as f:
    bundle = pickle.load(f)
ML = bundle["model"]

# --- C++ binaries (optional: Python fallback is used if they fail) ---
IS_WINDOWS = os.name == "nt"
CPP_DIR = os.path.join(BASE_DIR, "cpp")

def cpp_path(name):
    return os.path.join(CPP_DIR, name + (".exe" if IS_WINDOWS else ""))

TARIFF_EXE = cpp_path("tariff_calc")
TIPS_EXE = cpp_path("tips_calc")

def run_cpp(exe_path, payload):
    """Pipe JSON into a C++ binary and read JSON back."""
    proc = subprocess.run([exe_path], input=json.dumps(payload).encode("utf-8"),
                          capture_output=True, timeout=5)
    if proc.returncode != 0:
        raise RuntimeError(proc.stderr.decode() or proc.stdout.decode())
    return json.loads(proc.stdout.decode("utf-8"))

# ---------- Python fallbacks (same maths as the C++ code) ----------
SLABS = [(100, 22.46), (200, 24.85), (300, 25.33), (400, 26.33),
         (500, 26.82), (600, 27.81), (700, 28.97)]

def py_tariff(units):
    rate = next((r for limit, r in SLABS if units <= limit), 30.30)
    energy = units * rate
    fixed, meter = 200.0, 50.0
    gst, tax, duty = energy * 0.17, energy * 0.10, energy * 0.015
    total = energy + fixed + meter + gst + tax + duty
    r2 = lambda v: round(v, 2)
    return {"units": r2(units), "rate_per_unit": rate, "energy_cost": r2(energy),
            "gst": r2(gst), "income_tax": r2(tax), "electricity_duty": r2(duty),
            "fixed_charge": fixed, "meter_rent": meter, "total_bill": r2(total),
            "range_low": round(total * 0.95 / 10) * 10.0,
            "range_high": round(total * 1.05 / 10) * 10.0}

def py_tips(p):
    RATE, tips = 26.0, []
    n, hrs, temp, pump = p["ac_count"], p["ac_hours"], p["ac_temp"], p["water_pump_hours"]
    if n > 0 and hrs > 0:
        u = n * hrs * 30 * 1.5 * 0.06
        tips.append((f"Set AC to {temp + 1:.0f} degrees instead of {temp:.0f}", u))
        cut = min(1.0, hrs)
        tips.append((f"Run AC less per day ({hrs - cut:.1f} hrs vs {hrs:.1f} hrs)", n * cut * 30 * 1.5))
    if pump > 0:
        tips.append(("Reduce water pump by 15 min/day", pump * 0.25 * 30 * 0.75))
    tips.append(("Set fridge to 4C and clean coils", 12.0))
    tips = sorted(tips, key=lambda t: round(t[1] * RATE), reverse=True)[:3]
    arr = [{"tip_en": t, "save_units": round(u, 1), "save_rs": round(u * RATE)} for t, u in tips]
    return {"tips": arr,
            "total_units_saved": round(sum(a["save_units"] for a in arr), 1),
            "total_rs_saved": round(sum(a["save_rs"] for a in arr))}

def calc_bill(units):
    try:
        bill = run_cpp(TARIFF_EXE, {"units": units})
        needed = ("total_bill", "energy_cost", "gst", "income_tax", "electricity_duty",
                  "fixed_charge", "meter_rent", "range_low", "range_high")
        if all(k in bill for k in needed):
            return bill
    except Exception as e:
        print("C++ tariff failed, using Python fallback:", e)
    return py_tariff(units)

def calc_tips(payload):
    try:
        res = run_cpp(TIPS_EXE, payload)
        if "tips" in res:
            return res
    except Exception as e:
        print("C++ tips failed, using Python fallback:", e)
    return py_tips(payload)

# Extra % added for community events (applied once per selected event, capped)
EVENT_ADJ = {"muharram": 0.10, "wedding": 0.05, "transformer": 0.15,
             "generator_ups": 0.05, "other": 0.05}

def num(d, key, default=0.0):
    try:
        v = d.get(key, default)
        return float(v) if v not in (None, "") else float(default)
    except (TypeError, ValueError):
        return float(default)

@app.route("/")
def home():
    return send_from_directory(FRONTEND_DIR, "index.html")

@app.route("/api/health")
def health():
    """Open http://localhost:5000/api/health to test the Gemini key/model."""
    key = gemini_helper._get_key()
    test = generate_tips("English", [{"tip_en": "Test tip", "save_units": 1, "save_rs": 26}], 100, 3000)
    return jsonify({"key_found": bool(key),
                    "key_type": "vertex-express (AQ.)" if key.startswith("AQ.") else "gemini (AIza)" if key.startswith("AIza") else "unknown",
                    "gemini_working": gemini_helper.LAST_ERROR is None,
                    "last_error": gemini_helper.LAST_ERROR, "sample": test})

@app.route("/<path:filename>")
def frontend_files(filename):
    return send_from_directory(FRONTEND_DIR, filename)

@app.route("/predict", methods=["POST"])
def predict():
    d = request.get_json(silent=True) or {}
    try:
        for k in ("units_1", "units_2", "units_3"):
            if num(d, k) <= 0:
                return jsonify({"error": "Please enter units for all 3 past months."}), 400

        # units_1 = most recent month, units_3 = oldest (same order the model was trained on)
        X = np.array([[num(d, "units_1"), num(d, "units_2"), num(d, "units_3"),
                       num(d, "bill_1"), num(d, "tariff", 25.33)]])
        units = max(0.0, float(ML.predict(X)[0]))

        events = d.get("community_events") or []
        names = {e.get("event") for e in events if isinstance(e, dict)}
        adj = min(0.25, sum(EVENT_ADJ.get(n, 0) for n in names))
        units *= (1 + adj)

        bill = calc_bill(units)

        tips_result = calc_tips({
            "ac_count": num(d, "ac_count"), "ac_hours": num(d, "ac_hours"),
            "ac_temp": num(d, "ac_temp", 24), "water_pump_hours": num(d, "water_pump_hours"),
        })

        tips_text = generate_tips(d.get("language", "English"), tips_result["tips"],
                                  round(units, 1), bill["total_bill"])

        mae_key = "rf_mae" if bundle["type"] == "rf" else "lr_mae"
        return jsonify({
            "predicted_units": round(units, 1),
            "bill": bill,
            "tips": tips_text,
            "tips_structured": tips_result["tips"],
            "total_units_saved": tips_result["total_units_saved"],
            "total_rs_saved": tips_result["total_rs_saved"],
            "model_used": bundle["type"],
            "model_mae": round(bundle.get(mae_key, 0), 2),
        })
    except Exception as e:
        return jsonify({"error": str(e)}), 400

if __name__ == "__main__":
    app.run(debug=True, port=5000)
