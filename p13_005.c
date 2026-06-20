/*
 * Farida Aryani
 * 231524005
 * Sistem Terdistribusi - Tugas 13: MPI Matrix Multiplication
 * Deskripsi:
 * Program ini mengimplementasikan perkalian matriks menggunakan MPI.
 * Matriks A dan B dihasilkan secara acak, kemudian dibagi di antara proses MPI
 * untuk menghitung bagian dari matriks hasil C. Hasil akhir dikumpulkan di root
 * dan diverifikasi dengan hasil perkalian matriks secara sekuensial untuk ukuran kecil.
 * Program juga menampilkan distribusi pekerjaan di antara proses MPI dan waktu eksekusi.
 */

#include <stdio.h>
#include <stdlib.h>
#include <string.h>
#include <mpi.h>
#include <time.h>
#include <math.h>

/* Generate random matrix */
void generate_matrix(double *mat, int n) {
    for (int i = 0; i < n * n; i++) {
        mat[i] = (double)(rand() % 100) / 10.0;
    }
}

/* Sequential matrix multiplication for verification */
void seq_matmul(double *A, double *B, double *C, int n) {
    for (int i = 0; i < n; i++) {
        for (int j = 0; j < n; j++) {
            C[i * n + j] = 0.0;
            for (int k = 0; k < n; k++) {
                C[i * n + j] += A[i * n + k] * B[k * n + j];
            }
        }
    }
}

/* Verify result by comparing two matrices */
int verify_result(double *C1, double *C2, int n, double tol) {
    for (int i = 0; i < n * n; i++) {
        if (fabs(C1[i] - C2[i]) > tol) {
            return 0;
        }
    }
    return 1;
}

int main(int argc, char *argv[]) {
    int rank, size;
    int name_len;
    char processor_name[MPI_MAX_PROCESSOR_NAME];
    double *A = NULL, *B = NULL, *C = NULL;
    double *local_A, *local_C;
    double start_time, end_time;
    int n = 500; /* Default matrix size */

    /* Parse matrix size from argument */
    if (argc > 1) {
        n = atoi(argv[1]);
        if (n <= 0) {
            fprintf(stderr, "Invalid matrix size. Using default: 500\n");
            n = 500;
        }
    }

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);
    MPI_Get_processor_name(processor_name, &name_len);

    /* Rows per process */
    int rows_per_proc = n / size;
    int remainder = n % size;

    /* Each process gets rows_per_proc rows (simple split, ignoring remainder for demo) */
    /* For production: use Scatterv for uneven distribution */
    int local_rows = rows_per_proc;
    if (rank < remainder) local_rows++;

    /* Allocate local buffers */
    local_A = (double *)malloc(local_rows * n * sizeof(double));
    B       = (double *)malloc(n * n * sizeof(double));
    local_C = (double *)malloc(local_rows * n * sizeof(double));

    if (!local_A || !B || !local_C) {
        fprintf(stderr, "Memory allocation failed on rank %d\n", rank);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }

    /* ---- Root: initialize A and B ---- */
    if (rank == 0) {
        A = (double *)malloc(n * n * sizeof(double));
        C = (double *)malloc(n * n * sizeof(double));
        if (!A || !C) {
            fprintf(stderr, "Memory allocation failed on root\n");
            MPI_Abort(MPI_COMM_WORLD, 1);
        }

        srand(42);
        generate_matrix(A, n);
        generate_matrix(B, n);

        printf("============================================================\n");
        printf("  MPI Matrix Multiplication (MPICH)\n");
        printf("  Matrix Size  : %d x %d\n", n, n);
        printf("  MPI Processes: %d\n", size);
        printf("============================================================\n");
        fflush(stdout);
    }

    /* Broadcast B to all processes */
    MPI_Bcast(B, n * n, MPI_DOUBLE, 0, MPI_COMM_WORLD);

    /* ---- Scatter rows of A ---- */
    /* Build sendcounts and displs for Scatterv */
    int *sendcounts = (int *)malloc(size * sizeof(int));
    int *displs     = (int *)malloc(size * sizeof(int));
    int offset = 0;
    for (int i = 0; i < size; i++) {
        sendcounts[i] = (rows_per_proc + (i < remainder ? 1 : 0)) * n;
        displs[i] = offset;
        offset += sendcounts[i];
    }

    MPI_Scatterv(A, sendcounts, displs, MPI_DOUBLE,
                 local_A, local_rows * n, MPI_DOUBLE,
                 0, MPI_COMM_WORLD);

    int start_row = displs[rank] / n;
    int end_row = start_row + local_rows - 1;

    if (rank == 0) {
        printf("\n[Rank Work Distribution]\n");
    }

    for (int r = 0; r < size; r++) {
        MPI_Barrier(MPI_COMM_WORLD);
        if (rank == r) {
            if (local_rows > 0) {
                printf("  Rank %d on %-12s -> computes C rows %d to %d (%d rows)\n",
                       rank, processor_name, start_row, end_row, local_rows);
            } else {
                printf("  Rank %d on %-12s -> no rows assigned\n",
                       rank, processor_name);
            }
            fflush(stdout);
        }
    }
    MPI_Barrier(MPI_COMM_WORLD);

    /* ---- Parallel matrix multiply: local_rows of A × B ---- */
    MPI_Barrier(MPI_COMM_WORLD);
    start_time = MPI_Wtime();

    for (int i = 0; i < local_rows; i++) {
        for (int j = 0; j < n; j++) {
            double sum = 0.0;
            for (int k = 0; k < n; k++) {
                sum += local_A[i * n + k] * B[k * n + j];
            }
            local_C[i * n + j] = sum;
        }
    }

    MPI_Barrier(MPI_COMM_WORLD);
    end_time = MPI_Wtime();

    /* ---- Gather results ---- */
    int *recvcounts = sendcounts;
    int *recvdispls = displs;

    MPI_Gatherv(local_C, local_rows * n, MPI_DOUBLE,
                C, recvcounts, recvdispls, MPI_DOUBLE,
                0, MPI_COMM_WORLD);

    /* ---- Root: report results ---- */
    if (rank == 0) {
        double elapsed = end_time - start_time;

        printf("\n[Results]\n");
        printf("  Parallel Time : %.6f seconds\n", elapsed);
        printf("  Processes     : %d\n", size);
        printf("  Rows/Process  : ~%d\n", rows_per_proc);

        /* Optional: verify with sequential for small matrices */
        if (n <= 512) {
            double *C_seq = (double *)malloc(n * n * sizeof(double));
            if (C_seq) {
                double t_seq_start = MPI_Wtime();
                seq_matmul(A, B, C_seq, n);
                double t_seq_end   = MPI_Wtime();
                double seq_time    = t_seq_end - t_seq_start;

                int ok = verify_result(C, C_seq, n, 1e-6);
                printf("  Sequential Time: %.6f seconds\n", seq_time);
                printf("  Speedup        : %.2fx\n", seq_time / elapsed);
                printf("  Verification   : %s\n", ok ? "PASSED" : "FAILED");
                free(C_seq);
            }
        } else {
            printf("  (Verification skipped for large matrices)\n");
        }

        printf("============================================================\n\n");
        fflush(stdout);

        free(A);
        free(C);
    }

    free(local_A);
    free(B);
    free(local_C);
    free(sendcounts);
    free(displs);

    MPI_Finalize();
    return 0;
}
