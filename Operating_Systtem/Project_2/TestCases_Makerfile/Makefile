# Compiles all of the tests.
all: num_cores test1 test2 test3 test4 test5 test15 test7 test11 test12.

num_cores: num_cores.c
	gcc num_cores.c -o num_cores

test1: test1.c dispatchQueue.o
	gcc test1.c dispatchQueue.o -o test1 -pthread

test2: test2.c dispatchQueue.o
	gcc test2.c dispatchQueue.o -o test2 -pthread

test3: test3.c dispatchQueue.o
	gcc test3.c dispatchQueue.o -o test3 -pthread

test4: test4.c dispatchQueue.o
	gcc test4.c dispatchQueue.o -o test4 -pthread

test5: test5.c dispatchQueue.o
	gcc test5.c dispatchQueue.o -o test5 -pthread

test7: test7.c dispatchQueue.o
	gcc test7.c dispatchQueue.o -o test7 -pthread

test15: test15.c dispatchQueue.o
	gcc test15.c dispatchQueue.o -o test15 -pthread

test10: test10.c dispatchQueue.o
	gcc test10.c dispatchQueue.o -o test10 -pthread

test11: test11.c dispatchQueue.o
	gcc test11.c dispatchQueue.o -o test11 -pthread

test12: test12.c dispatchQueue.o
	gcc test12.c dispatchQueue.o -o test12 -pthread

test14: test14.c dispatchQueue.o
	gcc test14.c dispatchQueue.o -o test14 -pthread

test16: test16.c dispatchQueue.o
	gcc test16.c dispatchQueue.o -o test16 -pthread

test17: test17.c dispatchQueue.o
	gcc test17.c dispatchQueue.o -o test17 -pthread

test18: test18.c dispatchQueue.o
	gcc test18.c dispatchQueue.o -o test18 -pthread

test19: test19.c dispatchQueue.o
	gcc test19.c dispatchQueue.o -o test19 -pthread

test20: test20.c dispatchQueue.o
	gcc test20.c dispatchQueue.o -o test20 -pthread

test21: test21.c dispatchQueue.o
	gcc test21.c dispatchQueue.o -o test21 -pthread

test22: test22.c dispatchQueue.o
	gcc test22.c dispatchQueue.o -o test22 -pthread

test23: test23.c dispatchQueue.o
	gcc test23.c dispatchQueue.o -o test23 -pthread

test24: test24.c dispatchQueue.o
	gcc test24.c dispatchQueue.o -o test24 -pthread

test9: test9.c dispatchQueue.o
	gcc test9.c dispatchQueue.o -o test9 -pthread

test25: test25.c dispatchQueue.o
	gcc test25.c dispatchQueue.o -o test25 -pthread

test26: test26.c dispatchQueue.o
	gcc test26.c dispatchQueue.o -o test26 -pthread

test27: test27.c dispatchQueue.o
	gcc test27.c dispatchQueue.o -o test27 -pthread

dispatchQueue.o: dispatchQueue.c dispatchQueue.h
	gcc -c dispatchQueue.c
