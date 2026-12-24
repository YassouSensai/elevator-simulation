#define _POSIX_C_SOURCE 200809L

#include <errno.h>
#include <fcntl.h>
#include <pthread.h>
#include <semaphore.h>
#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <time.h>
#include <unistd.h>

#include "simulation.h"

#define FLOOR_COUNT 5
#define STOP_ID (-1)
#define MAX_ARRIVAL_DELAY_MS 5000

typedef struct {
    int id;
    int departure;
    int destination;
    long arrival_delay_ms;
} Passenger;

/* Shared one-slot buffer and synchronization primitives. */
static Passenger buffer;
static pthread_mutex_t buffer_mutex = PTHREAD_MUTEX_INITIALIZER;
static pthread_mutex_t output_mutex = PTHREAD_MUTEX_INITIALIZER;
static sem_t *empty;
static sem_t *full;

static void wait_sem(sem_t *sem) {
    while (sem_wait(sem) == -1) {
        if (errno != EINTR) {
            perror("sem_wait");
            exit(EXIT_FAILURE);
        }
    }
}

static void post_sem(sem_t *sem) {
    if (sem_post(sem) == -1) {
        perror("sem_post");
        exit(EXIT_FAILURE);
    }
}

static void sleep_ms(long milliseconds) {
    struct timespec delay = {
        .tv_sec = milliseconds / 1000,
        .tv_nsec = (milliseconds % 1000) * 1000000L
    };

    while (nanosleep(&delay, &delay) == -1 && errno == EINTR) {
        /* Resume the remaining delay after a signal. */
    }
}

/* Display floor numbers. */
static void show_header(void) {
    for (int i = 0; i < FLOOR_COUNT; i++) {
        printf("| %-6d ", i);
    }

    printf("| State\n");
}

/* Display the current elevator state. */
static void show_state(int floor, int passenger_id, const char *action) {
    pthread_mutex_lock(&output_mutex);

    for (int i = 0; i < FLOOR_COUNT; i++) {
        if (i != floor) {
            printf("| %-6s ", "");
        } else {
            char label[16];

            if (passenger_id < 0) {
                snprintf(label, sizeof label, "EL");
            } else {
                snprintf(label, sizeof label, "P%d", passenger_id);
            }

            printf("| [%-4s] ", label);
        }
    }

    printf("| <-- %s\n", action);
    pthread_mutex_unlock(&output_mutex);
}

static void move_elevator(int *floor, int target, int passenger_id,
                          const char *action) {
    while (*floor != target) {
        sleep_ms(250);
        *floor += target > *floor ? 1 : -1;
        show_state(*floor, passenger_id, action);
    }
}

/* A producer waits for the slot, writes its request, then signals the consumer. */
static void submit_request(Passenger passenger) {
    wait_sem(empty);

    pthread_mutex_lock(&buffer_mutex);
    buffer = passenger;
    pthread_mutex_unlock(&buffer_mutex);

    post_sem(full);
}

/* Producer thread: waits before requesting the elevator. */
static void *passenger_thread(void *arg) {
    Passenger passenger = *(const Passenger *)arg;

    /* Simulate passengers arriving at different times. */
    sleep_ms(passenger.arrival_delay_ms);

    pthread_mutex_lock(&output_mutex);
    printf("[PASSENGER %d] Request: %d -> %d\n",
           passenger.id, passenger.departure, passenger.destination);
    pthread_mutex_unlock(&output_mutex);

    submit_request(passenger);

    return NULL;
}

/* Consumer thread: processes passenger requests. */
static void *elevator_thread(void *arg) {
    (void)arg;
    int floor = 0;
    char action[80];

    show_state(floor, -1, "Waiting for requests");

    for (;;) {
        wait_sem(full);

        pthread_mutex_lock(&buffer_mutex);
        Passenger passenger = buffer;
        pthread_mutex_unlock(&buffer_mutex);

        /* Stop the elevator when the sentinel request is received. */
        if (passenger.id == STOP_ID) {
            break;
        }

        /* Move to the passenger's departure floor. */
        snprintf(action, sizeof action, "Picking up P%d", passenger.id);
        move_elevator(&floor, passenger.departure, -1, action);

        /* Pick up the passenger. */
        show_state(floor, -1, "Opening doors");
        sleep_ms(500);

        show_state(floor, passenger.id, "Passenger entered; closing doors");
        sleep_ms(500);

        /* Move to the passenger's destination floor. */
        snprintf(action, sizeof action,
                 "Transporting P%d to floor %d",
                 passenger.id, passenger.destination);

        move_elevator(&floor, passenger.destination, passenger.id, action);

        /* Drop off the passenger. */
        show_state(floor, passenger.id, "Opening doors");
        sleep_ms(500);

        snprintf(action, sizeof action,
                 "Passenger P%d arrived", passenger.id);

        show_state(floor, -1, action);

        /* The elevator is available only after the trip is complete. */
        post_sem(empty);
    }

    return NULL;
}

/* Named POSIX semaphores work on both macOS and Linux. */
static sem_t *create_semaphore(const char *suffix, unsigned int value) {
    char name[32];

    snprintf(name, sizeof name, "/elev-%ld-%s",
             (long)getpid(), suffix);

    sem_t *sem = sem_open(name, O_CREAT | O_EXCL, 0600, value);

    if (sem == SEM_FAILED) {
        perror("sem_open");
        return SEM_FAILED;
    }

    /* Remove the name now; the open semaphore lives until its handles close. */
    if (sem_unlink(name) == -1) {
        perror("sem_unlink");
        sem_close(sem);
        return SEM_FAILED;
    }

    return sem;
}

static void join_thread(pthread_t thread) {
    int error = pthread_join(thread, NULL);

    if (error != 0) {
        fprintf(stderr, "pthread_join: %s\n", strerror(error));
        exit(EXIT_FAILURE);
    }
}

/* Initialize, execute and clean up the simulation. */
int run_simulation(int passenger_count) {
    pthread_t elevator;

    pthread_t *threads = calloc(
        (size_t)passenger_count, sizeof *threads
    );

    Passenger *passengers = calloc(
        (size_t)passenger_count, sizeof *passengers
    );

    /* Check memory allocation. */
    if (threads == NULL || passengers == NULL) {
        fprintf(stderr, "Unable to allocate passenger data.\n");

        free(threads);
        free(passengers);

        return EXIT_FAILURE;
    }

    /* Initialize semaphores. */
    empty = create_semaphore("empty", 1);
    full = create_semaphore("full", 0);

    if (empty == SEM_FAILED || full == SEM_FAILED) {
        if (empty != SEM_FAILED) sem_close(empty);
        if (full != SEM_FAILED) sem_close(full);

        free(threads);
        free(passengers);

        return EXIT_FAILURE;
    }

    printf("\n=== Elevator simulation: %d passengers ===\n\n",
           passenger_count);

    show_header();

    /* Create the consumer thread. */
    int error = pthread_create(&elevator, NULL, elevator_thread, NULL);
    int created = 0;

    if (error != 0) {
        fprintf(stderr, "pthread_create (elevator): %s\n",
                strerror(error));
    } else {
        srand((unsigned int)time(NULL));

        /* Create producer threads. */
        for (int i = 0; i < passenger_count; i++) {
            passengers[i].id = i;
            passengers[i].departure = rand() % FLOOR_COUNT;

            do {
                passengers[i].destination = rand() % FLOOR_COUNT;
            } while (passengers[i].destination == passengers[i].departure);

            /* Generate an individual arrival delay. */
            passengers[i].arrival_delay_ms =
                rand() % (MAX_ARRIVAL_DELAY_MS + 1);

            error = pthread_create(
                &threads[i],
                NULL,
                passenger_thread,
                &passengers[i]
            );

            if (error != 0) {
                fprintf(stderr, "pthread_create (passenger): %s\n",
                        strerror(error));
                break;
            }

            created++;
        }

        /* Wait for all producer threads. */
        for (int i = 0; i < created; i++) {
            join_thread(threads[i]);
        }

        /* Wait for the last trip, then ask the consumer to stop. */
        submit_request((Passenger){ .id = STOP_ID });

        join_thread(elevator);
    }

    /* Release synchronization resources. */
    sem_close(empty);
    sem_close(full);

    pthread_mutex_destroy(&buffer_mutex);
    pthread_mutex_destroy(&output_mutex);

    /* Release dynamically allocated memory. */
    free(threads);
    free(passengers);

    if (created != passenger_count) {
        fprintf(stderr, "Only %d of %d passengers were served.\n",
                created, passenger_count);

        return EXIT_FAILURE;
    }

    printf("\n=== Simulation completed ===\n");

    return EXIT_SUCCESS;
}