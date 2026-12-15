// SPDX-License-Identifier: Apache-2.0

#ifndef _GNU_SOURCE
#define _GNU_SOURCE
#endif

#include <ctype.h>
#include <errno.h>
#include <fcntl.h>
#include <inttypes.h>
#include <linux/futex.h>
#include <poll.h>
#include <pthread.h>
#include <sched.h>
#include <stdbool.h>
#include <stdint.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <sys/mman.h>
#include <sys/stat.h>
#include <sys/syscall.h>
#include <sys/timerfd.h>
#include <sys/utsname.h>
#include <sys/wait.h>
#include <time.h>
#include <unistd.h>

enum {
    WORKER_COUNT = 4,
    WORKER_ROUNDS = 20000,
    BLOCK_4K = 4096,
    MIB = 1024 * 1024,
    TEST_SIZE = 256 * MIB,
    MILLISECONDS_PER_SECOND = 1000,
    NANOSECONDS_PER_MILLISECOND = 1000000,
    NANOSECONDS_PER_SECOND = 1000000000,
    SHORT_DELAY_MS = 10,
    WAIT_TIMEOUT_SECONDS = 5,
    MEMORY_TEST_PAGES = 3,
    IO_RANDOM_SEED = 10,
};

static void require(bool condition, const char *description)
{
    if (!condition) {
        fprintf(stderr, "FAIL %s\n", description);
        exit(EXIT_FAILURE);
    }
}

static uint64_t monotonic_ns(void)
{
    struct timespec now;
    require(clock_gettime(CLOCK_MONOTONIC, &now) == 0, "clock_gettime");
    return (uint64_t)now.tv_sec * NANOSECONDS_PER_SECOND + (uint64_t)now.tv_nsec;
}

static void print_test_environment(void)
{
    struct utsname info;
    require(uname(&info) == 0, "uname");
    printf("INFO kernel=%s arch=%s\n", info.release, info.machine);
}

struct worker {
    int cpu;
    unsigned int completed;
    pthread_barrier_t *start;
};

static void bind_current_thread(int cpu)
{
    cpu_set_t requested;
    cpu_set_t actual;
    CPU_ZERO(&requested);
    CPU_SET(cpu, &requested);
    require(sched_setaffinity(0, sizeof(requested), &requested) == 0, "sched_setaffinity");
    require(sched_getaffinity(0, sizeof(actual), &actual) == 0, "sched_getaffinity after bind");
    require(CPU_EQUAL(&requested, &actual), "affinity readback");
    require(sched_getcpu() == cpu, "current CPU matches requested affinity");
}

static void *run_worker(void *data)
{
    struct worker *worker = data;
    bind_current_thread(worker->cpu);
    int ready = pthread_barrier_wait(worker->start);
    require(ready == 0 || ready == PTHREAD_BARRIER_SERIAL_THREAD, "worker start barrier");
    for (unsigned int i = 0; i < WORKER_ROUNDS; ++i) {
        require(sched_yield() == 0, "sched_yield");
        ++worker->completed;
    }
    require(sched_getcpu() == worker->cpu, "worker CPU after yield loop");
    return NULL;
}

static void test_affinity_changes(const cpu_set_t *available, int first_cpu)
{
    cpu_set_t empty;
    cpu_set_t actual;
    CPU_ZERO(&empty);
    require(sched_setaffinity(0, sizeof(empty), &empty) == -1 && errno == EINVAL, "empty CPU mask rejected");
    require(sched_getaffinity(0, sizeof(actual), &actual) == 0 && CPU_EQUAL(available, &actual),
        "rejected mask preserves affinity");
    puts("PASS KRN-01 empty affinity mask rejected with EINVAL");

    int second_cpu = first_cpu + 1;
    while (second_cpu < CPU_SETSIZE && !CPU_ISSET(second_cpu, available)) {
        ++second_cpu;
    }
    if (second_cpu == CPU_SETSIZE) {
        puts("SKIP KRN-01 CPU migration requires two allowed CPUs");
        return;
    }
    bind_current_thread(first_cpu);
    bind_current_thread(second_cpu);
    require(sched_setaffinity(0, sizeof(*available), available) == 0, "restore original affinity");
    require(sched_getaffinity(0, sizeof(actual), &actual) == 0 && CPU_EQUAL(available, &actual),
        "restored affinity readback");
    printf("PASS KRN-01 CPU migration from=%d to=%d affinity restored\n", first_cpu, second_cpu);
}

static void test_sched(void)
{
    pthread_t threads[WORKER_COUNT];
    struct worker workers[WORKER_COUNT] = {0};
    cpu_set_t available;
    pthread_barrier_t start;
    require(sched_getaffinity(0, sizeof(available), &available) == 0, "sched_getaffinity main");
    int cpu = 0;
    while (cpu < CPU_SETSIZE && !CPU_ISSET(cpu, &available)) {
        ++cpu;
    }
    require(cpu < CPU_SETSIZE, "at least one allowed CPU");
    test_affinity_changes(&available, cpu);
    require(pthread_barrier_init(&start, NULL, WORKER_COUNT) == 0, "init worker barrier");
    for (size_t i = 0; i < WORKER_COUNT; ++i) {
        workers[i].cpu = cpu;
        workers[i].start = &start;
        require(pthread_create(&threads[i], NULL, run_worker, &workers[i]) == 0, "pthread_create");
    }
    for (size_t i = 0; i < WORKER_COUNT; ++i) {
        require(pthread_join(threads[i], NULL) == 0, "pthread_join");
        require(workers[i].completed == WORKER_ROUNDS, "worker completed all iterations");
        printf("worker=%zu cpu=%d completed=%u\n", i, cpu, workers[i].completed);
    }
    require(pthread_barrier_destroy(&start) == 0, "destroy worker barrier");
    puts("PASS KRN-01 affinity, competing threads and join");
}

static bool region_equals(const unsigned char *memory, size_t size, unsigned char value)
{
    for (size_t i = 0; i < size; ++i) {
        if (memory[i] != value) {
            return false;
        }
    }
    return true;
}

static void test_private_memory(void)
{
    size_t size = MIB;
    unsigned char *memory = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    require(memory != MAP_FAILED, "mmap private anonymous memory");
    memset(memory, 0x5a, size);
    require(region_equals(memory, size, 0x5a), "initial mapping data");
    pid_t child = fork();
    require(child >= 0, "fork");
    if (child == 0) {
        bool inherited = region_equals(memory, size, 0x5a);
        memset(memory, 0xa5, size);
        bool updated = region_equals(memory, size, 0xa5);
        int released = munmap(memory, size);
        _exit(inherited && updated && released == 0 ? EXIT_SUCCESS : EXIT_FAILURE);
    }
    int status;
    require(waitpid(child, &status, 0) == child, "waitpid");
    require(WIFEXITED(status) && WEXITSTATUS(status) == EXIT_SUCCESS, "child private write and munmap");
    require(region_equals(memory, size, 0x5a), "parent content unchanged after child private write");
    require(munmap(memory, size) == 0, "parent munmap");
}

static void test_page_permissions(unsigned char *page, size_t size)
{
    int pipe_fds[2];
    unsigned char value = 0xa5;
    require(pipe2(pipe_fds, O_CLOEXEC | O_NONBLOCK) == 0, "create pipe for memory protection test");
    require(write(pipe_fds[1], &value, sizeof(value)) == (ssize_t)sizeof(value), "seed protection test pipe");
    require(mprotect(page, size, PROT_READ) == 0, "protect middle page as read-only");
    require(region_equals(page, size, 0x5a), "protected page contents are readable");
    require(read(pipe_fds[0], page, sizeof(value)) == -1 && errno == EFAULT, "kernel rejects copy into read-only page");
    require(region_equals(page, size, 0x5a), "rejected write did not modify the protected page");
    require(mprotect(page, size, PROT_READ | PROT_WRITE) == 0, "restore middle page write access");
    require(read(pipe_fds[0], page, sizeof(value)) == (ssize_t)sizeof(value) && *page == value,
        "kernel copy succeeds after restoring write access");
    require(close(pipe_fds[0]) == 0, "close protection test pipe reader");
    require(close(pipe_fds[1]) == 0, "close protection test pipe writer");
}

static void test_memory(void)
{
    test_private_memory();

    long page_size = sysconf(_SC_PAGESIZE);
    require(page_size > 0, "read page size");
    size_t page = (size_t)page_size;
    size_t size = page * MEMORY_TEST_PAGES;
    unsigned char *memory = mmap(NULL, size, PROT_READ | PROT_WRITE, MAP_PRIVATE | MAP_ANONYMOUS, -1, 0);
    require(memory != MAP_FAILED, "map pages for memory protection test");
    memset(memory, 0x5a, size);
    unsigned char *middle = memory + page;
    test_page_permissions(middle, page);
    require(madvise(middle, page, MADV_DONTNEED) == 0, "discard private anonymous middle page");
    require(region_equals(middle, page, 0), "discarded page reads as zero");
    require(region_equals(memory, page, 0x5a) && region_equals(middle + page, page, 0x5a),
        "discard preserves neighboring pages");
    require(munmap(memory, size) == 0, "release protection test pages");
    printf("PASS KRN-02 mprotect EFAULT, MADV_DONTNEED and adjacent page contents page_size=%zu\n", page);
    puts("PASS KRN-02 mmap, fork COW, data verification and munmap");
}

static void test_timerfd(void)
{
    int fd = timerfd_create(CLOCK_MONOTONIC, TFD_CLOEXEC | TFD_NONBLOCK);
    require(fd >= 0, "create monotonic timerfd");
    struct itimerspec timer = { .it_value.tv_nsec = SHORT_DELAY_MS * NANOSECONDS_PER_MILLISECOND };
    struct pollfd event = { .fd = fd, .events = POLLIN };
    uint64_t count;
    require(read(fd, &count, sizeof(count)) == -1 && errno == EAGAIN, "unarmed timerfd has no event");
    uint64_t start = monotonic_ns();
    require(timerfd_settime(fd, 0, &timer, NULL) == 0, "arm one-shot timerfd");
    require(poll(&event, 1, WAIT_TIMEOUT_SECONDS * MILLISECONDS_PER_SECOND) == 1 && (event.revents & POLLIN) != 0,
        "poll for timerfd expiration");
    require(read(fd, &count, sizeof(count)) == (ssize_t)sizeof(count) && count == 1,
        "read one timerfd expiration");
    require(monotonic_ns() - start >= (uint64_t)timer.it_value.tv_nsec, "timerfd did not expire early");
    require(close(fd) == 0, "close timerfd");
    puts("PASS KRN-04 timerfd one-shot expiration and poll");
}

static void *wait_for_futex(void *data)
{
    const struct timespec timeout = { .tv_sec = WAIT_TIMEOUT_SECONDS };
    require(syscall(SYS_futex, data, FUTEX_WAIT_PRIVATE, 0, &timeout, NULL, 0) == 0,
        "futex waiter returned after wake");
    return NULL;
}

static void test_futex_wakeup(void)
{
    const struct timespec retry = { .tv_nsec = NANOSECONDS_PER_MILLISECOND };
    uint32_t futex = 0;
    pthread_t waiter;
    require(pthread_create(&waiter, NULL, wait_for_futex, &futex) == 0, "create futex waiter");
    uint64_t start = monotonic_ns();
    long woken;
    do {
        woken = syscall(SYS_futex, &futex, FUTEX_WAKE_PRIVATE, 1, NULL, NULL, 0);
        require(woken >= 0, "wake futex waiter");
        if (woken != 0) {
            break;
        }
        require(nanosleep(&retry, NULL) == 0, "wait for futex waiter to enter kernel");
    } while (monotonic_ns() - start < (uint64_t)WAIT_TIMEOUT_SECONDS * NANOSECONDS_PER_SECOND);
    require(woken == 1, "exactly one blocked futex waiter was woken");
    require(pthread_join(waiter, NULL) == 0, "join woken futex waiter");
    puts("PASS KRN-04 futex wake with a blocked thread");
}

static void test_timer_futex(void)
{
    const struct timespec delay = { .tv_nsec = SHORT_DELAY_MS * NANOSECONDS_PER_MILLISECOND };
    uint64_t start = monotonic_ns();
    require(nanosleep(&delay, NULL) == 0, "nanosleep");
    require(monotonic_ns() - start >= (uint64_t)delay.tv_nsec, "monotonic elapsed time");

    uint32_t futex = 0;
    long result = syscall(SYS_futex, &futex, FUTEX_WAIT_PRIVATE, 1, &delay, NULL, 0);
    require(result == -1 && errno == EAGAIN, "futex value-mismatch path");
    result = syscall(SYS_futex, &futex, FUTEX_WAIT_PRIVATE, 0, &delay, NULL, 0);
    require(result == -1 && errno == ETIMEDOUT, "futex timeout path");
    result = syscall(SYS_futex, &futex, FUTEX_WAKE_PRIVATE, 1, NULL, NULL, 0);
    require(result == 0, "futex wake without a waiter");
    test_timerfd();
    test_futex_wakeup();
    puts("PASS KRN-04 smoke timer and futex");
}

static void test_file(const char *directory)
{
    char path[4096];
    int length = snprintf(path, sizeof(path), "%s/kernel_probe.XXXXXX", directory);
    require(length > 0 && (size_t)length < sizeof(path), "test path length");
    int fd = mkstemp(path);
    require(fd >= 0, "create temporary file");
    require(unlink(path) == 0, "unlink temporary file");
    const char expected[] = "wukong100 kernel test";
    char actual[sizeof(expected)] = {0};
    require(write(fd, expected, sizeof(expected)) == (ssize_t)sizeof(expected), "write test file");
    require(fsync(fd) == 0, "fsync test file");
    require(pread(fd, actual, sizeof(actual), 0) == (ssize_t)sizeof(actual), "read test file");
    require(memcmp(expected, actual, sizeof(expected)) == 0, "file contents match");
    require(close(fd) == 0, "close test file");
    puts("PASS KRN-04 smoke file write, fsync, read and unlink");
}

static const char *report_field(const char *line, const char *label)
{
    size_t length = strlen(label);
    if (strncmp(line, label, length) != 0) {
        return NULL;
    }
    return line + length + strspn(line + length, " \t");
}

static bool report_id_matches(const char *field, long expected, char terminator)
{
    char *end;
    errno = 0;
    long value = strtol(field, &end, 10);
    return errno == 0 && end != field && *end == terminator && value == expected;
}

static bool check_crash_frame(FILE *report, char **line, size_t *capacity, long pid)
{
    bool fault_thread_matches = false;
    while (getline(line, capacity, report) >= 0) {
        const char *text = *line + strspn(*line, " \t");
        if (report_field(text, "Other thread info:") || report_field(text, "Registers:") ||
            report_field(text, "FaultStack:") || report_field(text, "Maps:")) {
            break;
        }
        const char *tid = report_field(text, "Tid:");
        if (tid != NULL) {
            if (fault_thread_matches || !report_id_matches(tid, pid, ',')) {
                break;
            }
            fault_thread_matches = true;
        }
        const char *address = report_field(text, "#00 pc ");
        if (address != NULL && fault_thread_matches) {
            char *end;
            errno = 0;
            uintmax_t pc = strtoumax(address, &end, 16);
            const char *module = end + strspn(end, " \t");
            return errno == 0 && pc > 0 && end > address && isblank((unsigned char)*end) &&
                *module != '\0' && !isspace((unsigned char)*module);
        }
    }
    return false;
}

static void check_dfx_report(const char *expected_pid, const char *path)
{
    char *end;
    errno = 0;
    long pid = strtol(expected_pid, &end, 10);
    require(errno == 0 && *end == '\0' && pid > 0, "dfx-check expects the PID printed by dfx");
    FILE *report = fopen(path, "r");
    require(report != NULL, "open the exported OHOS cppcrash text report");
    char *line = NULL;
    size_t capacity = 0;
    bool timestamp = false;
    bool pid_matches = false;
    bool process_matches = false;
    bool sigabrt = false;
    bool fault_thread = false;

    while (getline(&line, &capacity, report) >= 0) {
        line[strcspn(line, "\r\n")] = '\0';
        const char *value;
        if ((value = report_field(line, "Pid:")) != NULL) {
            pid_matches = report_id_matches(value, pid, '\0');
        } else if ((value = report_field(line, "Process name:")) != NULL) {
            const char *slash = strrchr(value, '/');
            const char *name = slash == NULL ? value : slash + 1;
            process_matches = strcmp(name, "basicTest") == 0 || strcmp(name, "erofs_probe") == 0;
        } else if ((value = report_field(line, "Timestamp:")) != NULL) {
            struct tm fields = {0};
            timestamp = strptime(value, "%Y-%m-%d %H:%M:%S", &fields) != NULL;
            printf("INFO cppcrash timestamp=%s\n", value);
        } else if ((value = report_field(line, "Reason:")) != NULL) {
            sigabrt = report_field(value, "Signal:SIGABRT(") != NULL;
        } else if (strcmp(line, "Fault thread info:") == 0) {
            fault_thread = true;
            break;
        }
    }
    bool frame_matches = fault_thread && check_crash_frame(report, &line, &capacity, pid);
    bool read_ok = !ferror(report);
    free(line);
    require(fclose(report) == 0 && read_ok, "read cppcrash report");
    require(timestamp, "cppcrash timestamp missing or invalid");
    require(pid_matches, "cppcrash PID does not match dfx trigger");
    require(process_matches, "cppcrash process must be basicTest or erofs_probe");
    require(sigabrt, "cppcrash reason is not SIGABRT");
    require(frame_matches, "cppcrash fault thread does not match dfx PID or lacks a native frame");
    printf("PASS KRN-03 cppcrash pid=%ld signal=SIGABRT fault frame recorded\n", pid);
}

struct io_options {
    const char *name;
    size_t block;
    bool direct;
    bool write;
    bool random_access;
};

static uint32_t next_random(uint32_t *state)
{
    *state ^= *state << 13;
    *state ^= *state >> 17;
    *state ^= *state << 5;
    return *state;
}

static int compare_latency(const void *a, const void *b)
{
    uint64_t left = *(const uint64_t *)a;
    uint64_t right = *(const uint64_t *)b;
    return (left > right) - (left < right);
}

static void run_io(const struct io_options *options, const char *path)
{
    int flags = (options->write ? O_WRONLY : O_RDONLY) | O_CLOEXEC | O_NOFOLLOW;
    int fd = open(path, flags | (options->direct ? O_DIRECT : 0));
    if (fd < 0) {
        perror(path);
        exit(EXIT_FAILURE);
    }
    struct stat st;
    require(fstat(fd, &st) == 0 && S_ISREG(st.st_mode) && st.st_size == TEST_SIZE,
        "existing regular test file must be exactly 256 MiB");
    void *buffer;
    require(posix_memalign(&buffer, BLOCK_4K, options->block) == 0, "aligned I/O buffer");
    const size_t operations = TEST_SIZE / options->block;
    uint64_t *latencies = calloc(operations, sizeof(*latencies));
    require(latencies != NULL, "latency samples");
    uint32_t random_state = IO_RANDOM_SEED;
    if (options->write) {
        uint32_t data_state = IO_RANDOM_SEED;
        uint32_t *words = buffer;
        for (size_t i = 0; i < options->block / sizeof(*words); ++i) {
            words[i] = next_random(&data_state);
        }
    } else if (!options->direct) {
        require(posix_fadvise(fd, 0, TEST_SIZE, POSIX_FADV_DONTNEED) == 0, "advise file cache eviction");
    }

    uint64_t start = monotonic_ns();
    for (size_t i = 0; i < operations; ++i) {
        size_t block = options->random_access ? next_random(&random_state) % operations : i;
        off_t offset = (off_t)(block * options->block);
        uint64_t before = monotonic_ns();
        ssize_t count = options->write ? pwrite(fd, buffer, options->block, offset)
                                       : pread(fd, buffer, options->block, offset);
        if (count < 0) {
            perror(options->name);
            exit(EXIT_FAILURE);
        }
        require(count == (ssize_t)options->block, "exact I/O byte count");
        latencies[i] = monotonic_ns() - before;
    }
    if (options->write) {
        require(fsync(fd) == 0, "final fsync");
    }
    uint64_t elapsed = monotonic_ns() - start;
    require(elapsed > 0, "positive elapsed time");
    qsort(latencies, operations, sizeof(*latencies), compare_latency);
    size_t p95 = (operations * 95 + 99) / 100 - 1;
    double seconds = (double)elapsed / NANOSECONDS_PER_SECOND;
    printf("mode=%s bytes=%d seconds=%.6f MiB/s=%.3f p95_io_us=%.3f IOPS=%.3f\n", options->name, TEST_SIZE,
        seconds, (TEST_SIZE / (double)MIB) / seconds, latencies[p95] / 1000.0, operations / seconds);
    free(latencies);
    free(buffer);
    require(close(fd) == 0, "close benchmark file");
}

int main(int argc, char **argv)
{
    const struct io_options benchmarks[] = {
        {"seq-read", MIB, true, false, false},
        {"seq-write", MIB, true, true, false},
        {"rand-read", BLOCK_4K, true, false, true},
        {"rand-write", BLOCK_4K, true, true, true},
        {"erofs-seq-read", MIB, false, false, false},
        {"erofs-rand-read", BLOCK_4K, false, false, true},
    };
    if (argc == 2 && strcmp(argv[1], "sched") == 0) {
        print_test_environment();
        test_sched();
    } else if (argc == 2 && strcmp(argv[1], "mem") == 0) {
        print_test_environment();
        test_memory();
    } else if (argc == 2 && strcmp(argv[1], "dfx") == 0) {
        printf("DFX trigger pid=%jd time=%jd signal=SIGABRT\n", (intmax_t)getpid(), (intmax_t)time(NULL));
        fflush(stdout);
        abort();
    } else if (argc == 4 && strcmp(argv[1], "dfx-check") == 0) {
        check_dfx_report(argv[2], argv[3]);
    } else if (argc == 3 && strcmp(argv[1], "basic") == 0) {
        print_test_environment();
        test_sched();
        test_memory();
        test_timer_futex();
        test_file(argv[2]);
        puts("PASS KRN-04 basic checks complete");
    } else {
        if (argc == 3) {
            for (size_t i = 0; i < sizeof(benchmarks) / sizeof(benchmarks[0]); ++i) {
                if (strcmp(argv[1], benchmarks[i].name) == 0) {
                    run_io(&benchmarks[i], argv[2]);
                    return EXIT_SUCCESS;
                }
            }
        }
        fprintf(stderr, "Usage: %s sched|mem|dfx | dfx-check PID CPPCRASH_FILE | basic DIRECTORY | "
            "seq-read|seq-write|rand-read|rand-write|erofs-seq-read|erofs-rand-read FILE\n", argv[0]);
        return EXIT_FAILURE;
    }
    return EXIT_SUCCESS;
}
