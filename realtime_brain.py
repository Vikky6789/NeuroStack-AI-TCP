import pandas as pd
import time
import os
from sklearn.ensemble import RandomForestRegressor

print("[AI] Brain Online. Waiting for data...")

# Initialize a dummy model just in case
last_prediction = 0

while True:
    try:
        # 1. Read the latest data
        if not os.path.exists('latency_data.csv'):
            time.sleep(1)
            continue
            
        df = pd.read_csv('latency_data.csv', names=['IP', 'Latency'])
        
        # We need at least 5 points to train
        if len(df) < 5:
            time.sleep(1)
            continue

        # 2. Prepare Data
        df['Prev_Latency'] = df['Latency'].shift(1)
        df['Rolling_Avg'] = df['Latency'].rolling(window=3).mean().shift(1)
        df = df.dropna()
        
        X = df[['Prev_Latency', 'Rolling_Avg']]
        y = df['Latency']

        # 3. Quick Train
        model = RandomForestRegressor(n_estimators=10, max_depth=3, random_state=42)
        model.fit(X, y)

        # 4. Predict for the NEXT packet
        # Use the very last data point as input
        last_row = df.iloc[-1]
        last_lat = last_row['Latency']
        last_avg = last_row['Rolling_Avg'] if not pd.isna(last_row['Rolling_Avg']) else last_lat
        
        pred = model.predict([[last_lat, last_avg]])[0]

        # 5. Write decision to file for C++ to read
        with open('next_prediction.txt', 'w') as f:
            f.write(str(int(pred)))
            
        print(f"[AI] Last: {int(last_lat)}us -> Prediction: {int(pred)}us")

    except Exception as e:
        pass

    # Update every 0.5 seconds
    time.sleep(0.5)