MPICC ?= mpicc
CFLAGS ?= -std=c11 -Wall -Wextra -Wpedantic -O2

TARGET := dispatcher
SERIAL_TARGET := serial_executor
SOURCES := src/main.c src/dispatcher.c src/worker.c src/job_executor.c \
	src/algorithms.c src/job_input.c src/scheduler.c src/serial_executor.c
SERIAL_SOURCES := src/serial_main.c src/serial_executor.c src/job_executor.c \
	src/algorithms.c src/job_input.c
ALGORITHM_TEST := tests/test_algorithms
SCHEDULER_TEST := tests/test_scheduler
JOB_INPUT_TEST := tests/test_job_input

.PHONY: all test clean

all: $(TARGET)

$(TARGET): $(SOURCES) include/algorithms.h include/dispatcher.h include/job.h \
	include/job_executor.h include/job_input.h include/mpi_protocol.h \
	include/scheduler.h include/worker.h include/serial_executor.h
	$(MPICC) $(CFLAGS) -Iinclude -o $@ $(SOURCES)

$(SERIAL_TARGET): $(SERIAL_SOURCES) include/algorithms.h include/job.h \
	include/job_executor.h include/job_input.h include/mpi_protocol.h \
	include/serial_executor.h
	$(CC) $(CFLAGS) -Iinclude -o $@ $(SERIAL_SOURCES)

$(ALGORITHM_TEST): tests/test_algorithms.c src/algorithms.c include/algorithms.h
	$(CC) $(CFLAGS) -Iinclude -o $@ tests/test_algorithms.c src/algorithms.c

$(SCHEDULER_TEST): tests/test_scheduler.c src/scheduler.c include/scheduler.h
	$(CC) $(CFLAGS) -Iinclude -o $@ tests/test_scheduler.c src/scheduler.c

$(JOB_INPUT_TEST): tests/test_job_input.c src/job_input.c include/job_input.h include/job.h
	$(CC) $(CFLAGS) -Iinclude -o $@ tests/test_job_input.c src/job_input.c

test: $(ALGORITHM_TEST) $(SCHEDULER_TEST) $(JOB_INPUT_TEST)
	./$(ALGORITHM_TEST)
	./$(SCHEDULER_TEST)
	./$(JOB_INPUT_TEST)

clean:
	rm -f $(TARGET) $(SERIAL_TARGET) $(ALGORITHM_TEST) $(SCHEDULER_TEST) $(JOB_INPUT_TEST) src/*.o
