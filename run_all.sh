#!/usr/bin/env bash
set -u

cd "$(dirname "$0")"
chmod +x "$0"

echo "[1/5] Compiling through Makefile..."
make
chmod +x ./niitos

echo "[2/5] Running every module and saving logs..."
# Menu options 1..5 run each module; option 6 runs the integrated complete demonstration.
printf '1\n2\n3\n4\n5\n6\n0\n' > automation_menu.txt
./niitos input.txt < automation_menu.txt > run.log 2> errors.log
run_status=$?
echo "Full run exit status: $run_status"

echo "[3/5] Extracting Average Waiting Time lines..."
grep "Average Waiting Time" run.log | sort -k4,4n | awk '{print}' | tee summary.txt | wc -l

echo "[4/5] Background process check (FIFO keeps the menu open)..."
rm -f simulator_fifo
mkfifo simulator_fifo
./niitos input.txt < simulator_fifo >> background.log 2>> errors.log &
sim_pid=$!
exec 3>simulator_fifo
printf '6\n' >&3
sleep 1
ps -o pid=,stat=,comm= -p "$sim_pid" || true
kill "$sim_pid" 2>/dev/null || true
wait "$sim_pid"
sim_status=$?
echo "Background simulator exit status after kill: $sim_status"
exec 3>&-
rm -f simulator_fifo

echo "[5/5] Restricting log permissions and listing files..."
chmod 640 run.log errors.log summary.txt background.log
ls -l run.log errors.log summary.txt background.log
exit "$run_status"
