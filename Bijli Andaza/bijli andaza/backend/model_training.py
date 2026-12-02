# backend/model_training.py
import pandas as pd
import numpy as np
import pickle
import os
from sklearn.model_selection import train_test_split
from sklearn.linear_model import LinearRegression
from sklearn.ensemble import RandomForestRegressor
from sklearn.metrics import mean_absolute_error, r2_score

np.random.seed(42)

# ---------- Load & clean ----------
df = pd.read_csv("data/RDDCP_dataset.csv")

# Keep only the first 5 real columns (drop Unnamed: 5 to Unnamed: 20)
df = df.iloc[:, :5]
df.columns = ["consumer_id", "units", "income", "slab", "tariff"]

# Drop all the empty trailing rows
df = df.dropna(subset=["consumer_id", "units"]).reset_index(drop=True)

df["units"]  = pd.to_numeric(df["units"], errors="coerce")
df["tariff"] = pd.to_numeric(df["tariff"], errors="coerce")

def tariff_from_units(u):
    if u <= 100: return 22.46
    if u <= 200: return 24.85
    if u <= 300: return 25.33
    if u <= 400: return 26.33
    if u <= 500: return 26.82
    if u <= 600: return 27.81
    if u <= 700: return 28.97
    return 30.30

df["tariff"] = df.apply(
    lambda r: r["tariff"] if pd.notna(r["tariff"]) else tariff_from_units(r["units"]),
    axis=1)

def parse_income(v):
    if pd.isna(v): return 60000.0
    s = str(v).lower()
    if "less than" in s:
        try: return float(s.split("less than")[1].strip())
        except: return 40000.0
    if "more than" in s:
        try: return float(s.split("more than")[1].strip())
        except: return 200000.0
    if " to " in s:
        try:
            a, b = s.split(" to ")
            return (float(a) + float(b)) / 2
        except: return 60000.0
    try: return float(s)
    except: return 60000.0

df["income"] = df["income"].apply(parse_income)
df = df.dropna(subset=["units"]).reset_index(drop=True)
print(f"Loaded {len(df)} consumers")

# ---------- Expand to monthly series ----------
season = {1: 0.85, 2: 0.88, 3: 0.95, 4: 1.05, 5: 1.15, 6: 1.22}
records = []
for _, row in df.iterrows():
    base = row["units"]
    for m in range(1, 7):
        units_m = max(50, base * season[m] * (1 + np.random.normal(0, 0.05)))
        bill_m  = units_m * row["tariff"]
        records.append({"consumer_id": row["consumer_id"], "month": m,
                        "units": round(units_m, 2), "bill": round(bill_m, 2),
                        "income": row["income"], "tariff": row["tariff"]})
df_long = pd.DataFrame(records)
print(f"Expanded to {len(df_long)} monthly records")

# ---------- Lag features ----------
X, y = [], []
for cid, g in df_long.groupby("consumer_id"):
    g = g.sort_values("month").reset_index(drop=True)
    for i in range(3, len(g)):
        X.append([g.loc[i-1,"units"], g.loc[i-2,"units"], g.loc[i-3,"units"],
                  g.loc[i-1,"bill"], g.loc[i-1,"tariff"]])
        y.append(g.loc[i, "units"])

X, y = np.array(X), np.array(y)
print(f"Training samples: {X.shape}")

# ---------- Train ----------
Xtr, Xte, ytr, yte = train_test_split(X, y, test_size=0.2, random_state=42)

lr = LinearRegression().fit(Xtr, ytr)
rf = RandomForestRegressor(n_estimators=100, random_state=42).fit(Xtr, ytr)

res = {
    "lr_mae": mean_absolute_error(yte, lr.predict(Xte)),
    "rf_mae": mean_absolute_error(yte, rf.predict(Xte)),
    "lr_r2":  r2_score(yte, lr.predict(Xte)),
    "rf_r2":  r2_score(yte, rf.predict(Xte)),
}
print(f"Linear Regression  MAE={res['lr_mae']:.2f}  R2={res['lr_r2']:.3f}")
print(f"Random Forest      MAE={res['rf_mae']:.2f}  R2={res['rf_r2']:.3f}")

best = rf if res["rf_mae"] < res["lr_mae"] else lr
best_type = "rf" if best is rf else "lr"

with open("model.pkl", "wb") as f:
    pickle.dump({"model": best, "type": best_type, **res}, f)
print(f"Saved model.pkl ({best_type.upper()})")