/*
 * trans.c - Matrix transpose B = A^T
 *
 * Each transpose function must have a prototype of the form:
 * void trans(int M, int N, int A[N][M], int B[M][N]);
 *
 * A transpose function is evaluated by counting the number of misses
 * on a 1KB direct mapped cache with a block size of 32 bytes.
 */
#include <stdio.h>
#include "cachelab.h"

int is_transpose(int M, int N, int A[N][M], int B[M][N]);

/*
 * transpose_submit - This is the solution transpose function that you
 *     will be graded on for Part B of the assignment. Do not change
 *     the description string "Transpose submission", as the driver
 *     searches for that string to identify the transpose function to
 *     be graded.
 */
char transpose_submit_desc[] = "Transpose submission";
void transpose_submit(int M, int N, int A[N][M], int B[M][N])
{
    int reg[8];

    /*
     * 32 x 32: 284 misses from matrix accesses.
     * Non-diagonal tiles: 12 * (8 A blocks + 8 B blocks) = 192.
     * Diagonal tiles: 4 * (8 A blocks + 8 B blocks + 7 B reloads) = 92.
     * test-trans reports 290 after 4 harness misses and 2 stack-canary misses.
     */
    if (M == 32 && N == 32) {
        for (int i = 0; i < N; i += 8) {
            for (int j = 0; j < M; j += 8) {
                for (int k = i; k < i + 8; k++) {
                    for (int r = 0; r < 8; r++) {
                        reg[r] = A[k][j + r];
                    }
                    for (int r = 0; r < 8; r++) {
                        B[j + r][k] = reg[r];
                    }
                }
            }
        }
        return;
    }

    /*
     * 64 x 64: 56 non-diagonal tiles * 16 + 8 diagonal tiles * 35
     * = 1176 misses from matrix accesses. A and B share sets on diagonal tiles.
     * test-trans reports 1182 after 4 harness misses and 2 stack-canary misses.
     */
    if (M == 64 && N == 64) {
        for (int i = 0; i < N; i += 8) {
            for (int j = 0; j < M; j += 8) {
                // Stage 1: 8 misses off the diagonal, 11 on it.
                for (int k = i; k < i + 4; k++) {
                    // read A first 4 lines at block 8 x 8
                    for (int r = 0; r < 8; r++) {
                        reg[r] = A[k][j + r];
                    }

                    // Finalize the upper-left quadrant and stage the
                    // transposed upper-right quadrant in the same four B rows.
                    for (int r = 0; r < 4; r++) {
                        B[j + r][k] = reg[r];
                        B[j + r][k + 4] = reg[r + 4];
                    }
                }

                // Stage 2: 8 misses off the diagonal, 15 on it.
                for (int k = j; k < j + 4; k++) {
                    // Read A's lower-left column (4 off-diagonal / 7 diagonal misses for this stage).
                    for (int r = 0; r < 4; r++) {
                        reg[r] = A[i + 4 + r][k];
                    }
                    // Read the staged values (0 off-diagonal / 4 diagonal misses for this stage).
                    for (int r = 0; r < 4; r++) {
                        reg[r + 4] = B[k][i + 4 + r];
                    }
                    // Finalize the current B row while it is cached (0 misses).
                    for (int r = 0; r < 4; r++) {
                        B[k][i + 4 + r] = reg[r];
                    }
                    // Move the staged values to their final B rows (4 misses for this stage).
                    for (int r = 0; r < 4; r++) {
                        B[k + 4][i + r] = reg[r + 4];
                    }
                }

                // Stage 3: finish the lower-right quadrant.
                // 0 misses off the diagonal, 9 on it (3 A reloads and 6 B reloads).
                for (int k = i + 4; k < i + 8; k++) {
                    for (int r = 4; r < 8; r++) {
                        reg[r] = A[k][j + r];
                    }
                    for (int r = 4; r < 8; r++) {
                        B[j + r][k] = reg[r];
                    }
                }
            }
        }
        return;
    }

    for (int i = 0; i < N; i += 17) {
        for (int j = 0; j < M; j += 17) {
            for (int r = i; r < i + 17 && r < N; ++r) {
                for (int c = j; c < j + 17 && c < M; ++c) {
                    B[c][r] = A[r][c];
                }
            }
        }
    }
}

/*
 * You can define additional transpose functions below. We've defined
 * a simple one below to help you get started.
 */

/*
 * trans - A simple baseline transpose function, not optimized for the cache.
 */
char trans_desc[] = "Simple row-wise scan transpose";
void trans(int M, int N, int A[N][M], int B[M][N])
{
    int i, j, tmp;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; j++) {
            tmp = A[i][j];
            B[j][i] = tmp;
        }
    }

}

/*
 * registerFunctions - This function registers your transpose
 *     functions with the driver.  At runtime, the driver will
 *     evaluate each of the registered functions and summarize their
 *     performance. This is a handy way to experiment with different
 *     transpose strategies.
 */
void registerFunctions()
{
    /* Register your solution function */
    registerTransFunction(transpose_submit, transpose_submit_desc);

    /* Register any additional transpose functions */
    registerTransFunction(trans, trans_desc);

}

/*
 * is_transpose - This helper function checks if B is the transpose of
 *     A. You can check the correctness of your transpose by calling
 *     it before returning from the transpose function.
 */
int is_transpose(int M, int N, int A[N][M], int B[M][N])
{
    int i, j;

    for (i = 0; i < N; i++) {
        for (j = 0; j < M; ++j) {
            if (A[i][j] != B[j][i]) {
                return 0;
            }
        }
    }
    return 1;
}

