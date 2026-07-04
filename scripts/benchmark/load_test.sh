#!/bin/bash
# Simple bash script to benchmark the health endpoint concurrently

echo "Starting benchmark..."
echo "Sending 100 parallel requests to http://localhost:8080/health..."

# Send 100 requests in the background
for i in {1..100}
do
   curl -s -o /dev/null -w "Request $i HTTP Status: %{http_code}\n" http://localhost:8080/health &
done

# Wait for all background requests to finish
wait

echo "Benchmark finished successfully!"
