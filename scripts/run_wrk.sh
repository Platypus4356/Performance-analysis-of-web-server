#!/bin/bash

URL="http://127.0.0.1:8080"
MODES=("single" "pthread" "select" "poll" "epoll")
CONNECTIONS=(100 1000 10000)
THREADS=("2" "4" "8")

mkdir -p results

for MODE in "${MODES[@]}"; do
    echo "========================================="
    echo "Testing Mode: $MODE"
    echo "========================================="
    
    RESULT_FILE="results/${MODE}.txt"
    echo "Results for $MODE" > "$RESULT_FILE"
    
    for i in "${!CONNECTIONS[@]}"; do
        CONN="${CONNECTIONS[$i]}"
        T="${THREADS[$i]}"
        
        echo "Starting server in $MODE mode (No Logging for Benchmarks)..."
        ./server 8080 --mode=$MODE >> "$RESULT_FILE" 2>&1 &
        SERVER_PID=$!
        
        sleep 1
        
        # Start CPU monitoring in background
        pidstat -p $SERVER_PID 1 > "results/${MODE}_${CONN}_cpu.txt" &
        PIDSTAT_PID=$!
        
        echo "Running wrk with $CONN connections..."
        echo "Load: $CONN clients" >> "$RESULT_FILE"
        wrk -t$T -c$CONN -d5s $URL >> "$RESULT_FILE" 2>&1
        echo "" >> "$RESULT_FILE"
        
        echo "Stopping server..."
        kill -INT $SERVER_PID 2>/dev/null
        wait $SERVER_PID 2>/dev/null
        kill $PIDSTAT_PID 2>/dev/null
        sleep 1
    done
done

echo "All tests finished!"