cat <<EOF
Various ways to run the same program with different
heap sizes under default HotSpot JVM
EOF
echo Default Heap Size
time java LargeLiveHeap 1000 10000
echo Restricting to 105 MB max
time java -Xmx105M LargeLiveHeap 1000 10000
echo Restricting to 120 MB max
time java -Xmx120M LargeLiveHeap 1000 10000
echo Restricting to 512 MB max
time java -Xmx512M LargeLiveHeap 1000 10000
echo Restricting to 512 MB initial and 512 MB max
time java -Xms512M -Xmx512M LargeLiveHeap 1000 10000
echo Restricting to 1536 MB initial and 1536 MB max
time java -Xms1536M -Xmx1536M LargeLiveHeap 1000 10000
