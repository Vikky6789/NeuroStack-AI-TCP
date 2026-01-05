#!/bin/bash

# 1. SETUP & SEEDING
echo "[*] Compiling C++ Stack..."
g++ src/main.cpp -o neuro_stack
sudo iptables -A OUTPUT -p tcp --tcp-flags RST RST -j DROP 2>/dev/null

echo "[*] Seeding 'Good' Network Data (15 fake points)..."
# Clean slate
sudo rm -f latency_data.csv
for i in {1..15}; do
    lat=$((15000 + RANDOM % 10000))
    echo "172.28.80.1,$lat" >> latency_data.csv
done

# 2. START AI
echo "[*] Starting AI Brain..."
echo "0" > next_prediction.txt
source venv/bin/activate
python3 realtime_brain.py > brain_log.txt 2>&1 &
PID_BRAIN=$!

# Background traffic to help connectivity
(while true; do curl -s -o /dev/null --max-time 1 http://www.google.com; sleep 0.5; done) &
PID_TRAFFIC=$!

echo "[*] System Online. Loop Starting..."
echo "------------------------------------------------"

for i in {1..10}
do
    echo "Cycle #$i"
    
    # --- A. CHECK AI PREDICTION ---
    PRED=$(cat next_prediction.txt 2>/dev/null)
    if [ -z "$PRED" ]; then PRED=0; fi

    echo "   [AI INPUT] Predicted Latency: ${PRED}us"
    
    if [ "$PRED" -gt "40000" ]; then
        echo "   [DECISION] !!! CONGESTION DETECTED (>$PRED) !!!"
        echo "   [ACTION]   PAUSING for 3 seconds to let buffer clear..."
        sleep 3
    else
        echo "   [DECISION] Network Good. Sending Packet..."
    fi

    # --- B. RUN C++ STACK ---
    # Run with timeout. If it hangs, we kill it.
    sudo timeout 2s ./neuro_stack eth0 > temp_log.txt
    
    # --- C. CHECK SOURCE ---
    if grep -q "SUCCESS" temp_log.txt; then
        # *** REAL DATA FROM GOOGLE ***
        LATENCY=$(grep "Received SYN-ACK" temp_log.txt | awk '{print $4}')
        echo "   [SOURCE: GOOGLE] *** REAL SUCCESS *** RTT: $LATENCY us"
    else
        # --- SIMULATED DATA (Fallback) ---
        SIM_LAT=$((20000 + RANDOM % 10000))
        
        # ON CYCLE 5, WE FORCE A SPIKE
        if [ "$i" -eq 5 ]; then
            SIM_LAT=65000
            echo "   [CHAOS]          Injecting ARTIFICIAL LAG SPIKE..."
        fi
        
        echo "   [SOURCE: SIMULATION] (Timeout Fallback) RTT: $SIM_LAT us"
        
        # Write to CSV so AI sees it
        echo "172.28.80.1,$SIM_LAT" >> latency_data.csv
    fi
    
    echo "------------------------------------------------"
    sleep 1
done

# Cleanup
kill $PID_BRAIN
kill $PID_TRAFFIC
rm temp_log.txt
echo "[*] Demo Complete."