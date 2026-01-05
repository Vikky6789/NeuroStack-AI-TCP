import pandas as pd
import numpy as np
from sklearn.ensemble import RandomForestRegressor
from sklearn.metrics import mean_absolute_error
import joblib

# 1. Load the Data
print("[*] Loading latency data...")
try:
    df = pd.read_csv('latency_data.csv', names=['IP', 'Latency'])
except FileNotFoundError:
    print("Error: latency_data.csv not found. Run the C++ stack first!")
    exit()

# 2. Feature Engineering
# Create the "Past" to predict the "Future"
df['Prev_Latency'] = df['Latency'].shift(1)
df['Rolling_Avg'] = df['Latency'].rolling(window=3).mean().shift(1)
df = df.dropna()

print(f"[*] Training on {len(df)} data points...")

X = df[['Prev_Latency', 'Rolling_Avg']] 
y = df['Latency']

# 3. Train the "Smart" Model (Random Forest)
# n_estimators=50:  Ask 50 small trees for their opinion
# max_depth=5:      Keep trees shallow so they are FAST to execute
print("[*] Training Random Forest Regressor...")
model = RandomForestRegressor(n_estimators=50, max_depth=5, random_state=42)
model.fit(X, y)

# 4. Evaluate Performance
importances = model.feature_importances_
predictions = model.predict(X)
error = mean_absolute_error(y, predictions)

print(f"[*] Model Trained Successfully!")
print(f"    ---------------------------------------")
print(f"    Feature Importance (Which input matters?):")
print(f"      - Previous Latency: {importances[0]*100:.1f}%")
print(f"      - Rolling Average:  {importances[1]*100:.1f}%")
print(f"    ---------------------------------------")
print(f"    Average Error: +/- {error:.2f} microseconds")
print(f"    ---------------------------------------")

# 5. Speed Test (Prediction)
# Test with a hypothetical "Spike" scenario
test_val = np.array([[50000, 52000]], dtype=np.float32) 
prediction = model.predict(test_val)

print(f"[*] REAL-TIME TEST:")
print(f"    Input: Last packet took 50,000us")
print(f"    Prediction: Next packet will take {prediction[0]:.0f}us")

# 6. Save
joblib.dump(model, 'latency_predictor.pkl')
print("[*] Model saved to latency_predictor.pkl")


# 8.8.8.8,61512
# 8.8.8.8,34029
# 8.8.8.8,35913
# 8.8.8.8,37885
# 8.8.8.8,34774
# 8.8.8.8,34824
# 8.8.8.8,116402869
# 8.8.8.8,34570
# 8.8.8.8,38043
# 8.8.8.8,34042
# 8.8.8.8,35784
# 8.8.8.8,34541
# 8.8.8.8,35651
