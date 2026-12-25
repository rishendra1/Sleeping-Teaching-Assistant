#define _POSIX_C_SOURCE 200809L

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <pthread.h>
#include <semaphore.h>
#include <time.h>
#include <errno.h>

#define NUM_STUDENTS 5
#define WAITING_CHAIRS 3
#define HELP_TIME_MS 1200
#define RETRY_DELAY_MS 500

typedef struct {
    int id;
    sem_t called;
    sem_t help_done;
} Student;

static Student *waiting_queue[WAITING_CHAIRS];
static int front = 0;
static int rear = 0;
static int waiting_count = 0;
static int closing = 0;

static pthread_mutex_t queue_mutex = PTHREAD_MUTEX_INITIALIZER;
static sem_t students_waiting;

static void delay_ms(long milliseconds)
{
    struct timespec req, rem;
    req.tv_sec = milliseconds / 1000;
    req.tv_nsec = (milliseconds % 1000) * 1000000L;

    while (nanosleep(&req, &rem) == -1) {
        if (errno != EINTR) {
            perror("nanosleep");
            exit(EXIT_FAILURE);
        }
        req = rem;
    }
}

static void semaphore_wait(sem_t *sem)
{
    while (sem_wait(sem) == -1) {
        if (errno != EINTR) {
            perror("sem_wait");
            exit(EXIT_FAILURE);
        }
    }
}

static void semaphore_post(sem_t *sem)
{
    if (sem_post(sem) == -1) {
        perror("sem_post");
        exit(EXIT_FAILURE);
    }
}

static void lock_queue(void)
{
    int rc = pthread_mutex_lock(&queue_mutex);
    if (rc != 0) {
        fprintf(stderr, "pthread_mutex_lock failed: %s\n", strerror(rc));
        exit(EXIT_FAILURE);
    }
}

static void unlock_queue(void)
{
    int rc = pthread_mutex_unlock(&queue_mutex);
    if (rc != 0) {
        fprintf(stderr, "pthread_mutex_unlock failed: %s\n", strerror(rc));
        exit(EXIT_FAILURE);
    }
}

static void enqueue_student(Student *student)
{
    waiting_queue[rear] = student;
    rear = (rear + 1) % WAITING_CHAIRS;
    waiting_count++;
}

static Student *dequeue_student(void)
{
    Student *student = waiting_queue[front];
    front = (front + 1) % WAITING_CHAIRS;
    waiting_count--;
    return student;
}

static void *student_activity(void *arg)
{
    Student *student = (Student *)arg;

    delay_ms((long)((student->id % 5) * 180));

    printf("[Student %02d] Arrived at the TA's office.\n", student->id);

    while (1) {
        lock_queue();

        if (waiting_count < WAITING_CHAIRS) {
            enqueue_student(student);
            printf("[Student %02d] Sat in waiting room. Waiting chairs occupied: %d/%d.\n",
                   student->id, waiting_count, WAITING_CHAIRS);
            semaphore_post(&students_waiting);
            unlock_queue();
            break;
        }

        printf("[Student %02d] All %d waiting chairs full. Leaving and trying again later.\n",
               student->id, WAITING_CHAIRS);
        unlock_queue();
        delay_ms(RETRY_DELAY_MS);
    }

    semaphore_wait(&student->called);
    printf("[Student %02d] Entered the TA's office.\n", student->id);

    semaphore_wait(&student->help_done);
    printf("[Student %02d] Got help and left the office.\n", student->id);

    return NULL;
}

static void *ta_activity(void *arg)
{
    int sleeping = 0;
    (void)arg;

    printf("[TA] Teaching Assistant is ready for office hours.\n");

    while (1) {
        lock_queue();

        if (closing && waiting_count == 0) {
            unlock_queue();
            break;
        }

        if (waiting_count == 0) {
            if (!sleeping) {
                printf("[TA] No students waiting. TA is sleeping...\n");
                sleeping = 1;
            }
            unlock_queue();

            semaphore_wait(&students_waiting);
            continue;
        }

        sleeping = 0;
        Student *student = dequeue_student();
        printf("[TA] Calling Student %02d. Waiting chairs occupied: %d/%d.\n",
               student->id, waiting_count, WAITING_CHAIRS);
        unlock_queue();

        semaphore_post(&student->called);

        printf("[TA] Helping Student %02d...\n", student->id);
        delay_ms(HELP_TIME_MS);
        printf("[TA] Finished helping Student %02d.\n", student->id);

        semaphore_post(&student->help_done);
    }

    printf("[TA] Office hours are over. TA is leaving.\n");
    return NULL;
}

int main(void)
{
    pthread_t ta_thread;
    pthread_t student_threads[NUM_STUDENTS];
    Student students[NUM_STUDENTS];

    int sem_initialized_count = 0;
    int students_created = 0;
    int ta_created = 0;
    int exit_status = EXIT_SUCCESS;

    setvbuf(stdout, NULL, _IONBF, 0);

    if (sem_init(&students_waiting, 0, 0) == -1) {
        perror("sem_init (students_waiting)");
        return EXIT_FAILURE;
    }

    for (int i = 0; i < NUM_STUDENTS; i++) {
        students[i].id = i + 1;

        if (sem_init(&students[i].called, 0, 0) == -1) {
            perror("sem_init (called)");
            exit_status = EXIT_FAILURE;
            goto cleanup;
        }

        if (sem_init(&students[i].help_done, 0, 0) == -1) {
            perror("sem_init (help_done)");
            sem_destroy(&students[i].called);
            exit_status = EXIT_FAILURE;
            goto cleanup;
        }

        sem_initialized_count++;
    }

    if (pthread_create(&ta_thread, NULL, ta_activity, NULL) != 0) {
        perror("pthread_create (TA)");
        exit_status = EXIT_FAILURE;
        goto cleanup;
    }
    ta_created = 1;

    for (int i = 0; i < NUM_STUDENTS; i++) {
        int rc = pthread_create(&student_threads[i], NULL, student_activity, &students[i]);
        if (rc != 0) {
            fprintf(stderr, "pthread_create (Student %d) failed: %s\n", i + 1, strerror(rc));
            exit_status = EXIT_FAILURE;
            break;
        }
        students_created++;
        delay_ms(150);
    }

    for (int i = 0; i < students_created; i++) {
        int rc = pthread_join(student_threads[i], NULL);
        if (rc != 0) {
            fprintf(stderr, "pthread_join (Student %d) failed: %s\n", i + 1, strerror(rc));
            exit_status = EXIT_FAILURE;
        }
    }

    if (ta_created) {
        lock_queue();
        closing = 1;
        unlock_queue();

        semaphore_post(&students_waiting);

        int rc = pthread_join(ta_thread, NULL);
        if (rc != 0) {
            fprintf(stderr, "pthread_join (TA) failed: %s\n", strerror(rc));
            exit_status = EXIT_FAILURE;
        }
    }

    printf("\n========== SIMULATION SUMMARY ==========\n");
    printf("Total students         : %d\n", students_created);
    printf("Waiting room chairs    : %d\n", WAITING_CHAIRS);
    printf("Status                 : Completed\n");
    printf("=========================================\n");

cleanup:
    for (int i = 0; i < sem_initialized_count; i++) {
        sem_destroy(&students[i].called);
        sem_destroy(&students[i].help_done);
    }

    sem_destroy(&students_waiting);
    pthread_mutex_destroy(&queue_mutex);

    return exit_status;
}
