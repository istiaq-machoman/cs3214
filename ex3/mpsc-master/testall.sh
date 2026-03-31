TESTS="test1 test2 test3 test4 test5 test6\
    test7 test8 test9 test10 test11 test12 test_multi"

make clean
make -j all

for test in ${TESTS}
do
    timeout --foreground 3 ./${test}
done

echo Doing additional testing for test_multi
for s in $(seq 1 50)
do
    echo -n "Additional run ${s} for "
    SEED=${s} timeout 3 ./test_multi
done

echo Now running under valgrind

for test in ${TESTS}
do
    LOGFILE=${test}.valgrind.log
    timeout --foreground 5 valgrind --leak-check=full --log-file=${LOGFILE} ./${test}
    SUCCESS=$(grep -c 'ERROR SUMMARY: 0 errors from 0 contexts' $LOGFILE)
    if [ ${SUCCESS}"" = "1" ];
    then
        echo ${test} valgrind ok
        /bin/rm ${LOGFILE}
    else
        echo ${test} valgrind had errors
    fi
done

echo Now running under helgrind

for test in ${TESTS}
do
    LOGFILE=${test}.helgrind.log
    timeout --foreground 5 valgrind --log-file=${LOGFILE} --tool=helgrind --suppressions=ignore-semtimed-wait.supp ./${test}
    SUCCESS=$(grep -c 'ERROR SUMMARY: 0 errors from 0 contexts' $LOGFILE)
    if [ ${SUCCESS}"" = "1" ];
    then
        echo ${test} helgrind ok
        /bin/rm ${LOGFILE}
    else
        echo ${test} helgrind had errors
    fi
done

