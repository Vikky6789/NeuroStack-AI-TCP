#!/bin/bash

# 1. Apply Firewall Rule
sudo iptables -A OUTPUT -p tcp --tcp-flags RST RST -j DROP 2>/dev/null

# 2. Compile
echo "[*] Compiling..."
g++ src/main.cpp -o neuro_stack

# 3. Start a Background Heartbeat
# This hits Google every 0.5 seconds to keep the virtual router awake.
# We save its Process ID (PID) so we can kill it later.
echo "[*] Starting background traffic generator..."
(while true; do curl -s -o /dev/null --max-time 1 http://www.google.com; sleep 0.5; done) &
bg_pid=$!

echo "[*] Starting Data Collection Loop (15 iterations)..."

for i in {1..15}
do
    echo -n "--- Run #$i: "

    # 4. Run C++ Stack with longer timeout (5s)
    sudo timeout 5s ./neuro_stack eth0 > temp_log.txt &
    PID_STACK=$!

    # Wait for it to finish
    wait $PID_STACK

    # 5. Check Success
    if grep -q "SUCCESS" temp_log.txt; then
        echo "SUCCESS"
    else
        echo "RETRYING..."
    fi

    # Tiny pause to let the socket release
    sleep 0.2
done

# 6. Kill the background heartbeat
kill $bg_pid
rm temp_log.txt

echo "[*] Done. CSV Line Count:"
wc -l latency_data.csv