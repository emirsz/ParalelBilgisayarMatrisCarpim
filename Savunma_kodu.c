#include <stdio.h>
#include <stdlib.h>
#include <mpi.h>

void read_matrix(const char* filename, int** matrix, int* N) {
    FILE *file = fopen(filename, "r");
    if (file == NULL) {
        printf("Hata: %s dosyasi acilamadi!\n", filename);
        MPI_Abort(MPI_COMM_WORLD, 1);
    }
    
   
    fscanf(file, "%d", N);
    
    
    char c;
    while ((c = fgetc(file)) != '\n' && c != EOF);
    
    *matrix = (int*)malloc((*N) * (*N) * sizeof(int));
    
    
    for (int i = 0; i < (*N) * (*N); i++) {
        fscanf(file, "%d", &(*matrix)[i]);
        fscanf(file, ","); 
    }
    fclose(file);
}

int main(int argc, char** argv) {
    int rank, size;
    int N;
    int *A = NULL, *B = NULL, *C = NULL;
    int *local_A = NULL, *local_C = NULL;
    double start_time, end_time;

    MPI_Init(&argc, &argv);
    MPI_Comm_rank(MPI_COMM_WORLD, &rank);
    MPI_Comm_size(MPI_COMM_WORLD, &size);

    // Master process (Rank 0) dosyalari okur
    if (rank == 0) {
        read_matrix("A.csv", &A, &N);
        read_matrix("B.csv", &B, &N);
        C = (int*)malloc(N * N * sizeof(int));
    }

    // Matris boyutunu tum process'lere bildir
    MPI_Bcast(&N, 1, MPI_INT, 0, MPI_COMM_WORLD);

    if (rank != 0) {
        B = (int*)malloc(N * N * sizeof(int));
    }
    MPI_Bcast(B, N * N, MPI_INT, 0, MPI_COMM_WORLD);

    //tüm kalanı rank 0a ver
    int base_rows = N / size;   // 26 / 4 = 6
    int remainder = N % size;   // 26 % 4 = 2
    
    int local_rows = base_rows;
    if (rank == 0) {
        local_rows += remainder; // Rank 0 tüm artan satırları almalı
    }

    // Scatterv ve Gatherv için dizi boyutlarını ve başlangıç noktalarını tutacak diziler
    int *sendcounts = (int*)malloc(size * sizeof(int));
    int *displs = (int*)malloc(size * sizeof(int));

    int sum = 0;
    for (int i = 0; i < size; i++) {
        int rows_for_i = base_rows;
        if (i == 0) {
            rows_for_i += remainder; // Dağıtım haritasında da Rank 0'a kalanı ekleme
        }
        sendcounts[i] = rows_for_i * N; // Her işlemciye gidecek toplam eleman sayısı
        displs[i] = sum;                // Verinin A matrisindeki başlangıç noktası
        sum += sendcounts[i];
    }
    

    local_A = (int*)malloc(local_rows * N * sizeof(int));
    local_C = (int*)malloc(local_rows * N * sizeof(int));

    
    MPI_Scatterv(A, sendcounts, displs, MPI_INT, 
                 local_A, local_rows * N, MPI_INT, 
                 0, MPI_COMM_WORLD);

    // local_A yazdırma 
    if (rank == 0) {
        printf("--- Rank 0'in aldigi local_A matrisi (%d satir) ---\n", local_rows);
        for (int i = 0; i < local_rows; i++) {
            for (int j = 0; j < N; j++) {
                printf("%d ", local_A[i * N + j]);
            }
            printf("\n");
        }
        printf("--------------------------------------------------\n\n");
    }

    
    MPI_Barrier(MPI_COMM_WORLD); 
    start_time = MPI_Wtime();

    for (int i = 0; i < local_rows; i++) {
        for (int j = 0; j < N; j++) {
            local_C[i * N + j] = 0;
            for (int k = 0; k < N; k++) {
                local_C[i * N + j] += local_A[i * N + k] * B[k * N + j];
            }
        }
    }

    MPI_Barrier(MPI_COMM_WORLD);
    end_time = MPI_Wtime();
    

    
    MPI_Gatherv(local_C, local_rows * N, MPI_INT, 
                C, sendcounts, displs, MPI_INT, 
                0, MPI_COMM_WORLD);

    
    if (rank == 0) {
        printf("Matris boyutu: %dx%d\n", N, N);
        printf("Kullanilan Islemci (Core) Sayisi: %d\n", size);
        printf("Hesaplama Suresi: %f saniye\n", end_time - start_time);
        
        // Cikti kontrolu büyük matrisleri yazdırmıyoruz terminal çökmesin diye ama sayı arttırılabilir 
        if (N <= 10) {
            printf("\nSonuc Matrisi (C):\n");
            for (int i = 0; i < N; i++) {
                for (int j = 0; j < N; j++) {
                    printf("%d ", C[i * N + j]);
                }
                printf("\n");
            }
        }
    }

    
    free(local_A);
    free(local_C);
    free(sendcounts); 
    free(displs);     
    free(B);
    if (rank == 0) {
        free(A);
        free(C);
    }

    MPI_Finalize();
    return 0;
}