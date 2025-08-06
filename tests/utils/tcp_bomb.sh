#!/bin/bash

# Check usage
if [ $# -ne 2 ]; then
    echo "Usage: $0 <num_connections> <port>"
    exit 1
fi

NUM_CONN=$1
HOST=localhost
PORT=$2
SLEEP_TIME=10
PIDS=()

# Start connections
echo "Opening $NUM_CONN connections to $HOST:$PORT"
for ((i = 0; i < NUM_CONN; i++)); do
    (sleep $SLEEP_TIME | nc $HOST $PORT) &
    PIDS+=($!)
done

echo "All connections opened. Holding for $SLEEP_TIME seconds..."
sleep $SLEEP_TIME

echo "Closing connections..."
for pid in "${PIDS[@]}"; do
    # Kill the background process group to ensure nc and sleep are terminated
    kill -9 "$pid" 2>/dev/null || true
done

echo "Done."
