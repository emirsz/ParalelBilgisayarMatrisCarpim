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
    *matrix = (int*)malloc((*N) * (*N) * sizeof(int));
    
    for (int i = 0; i < (*N) * (*N); i++) {
        fscanf(file, "%d", &(*matrix)[i]);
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
        read_matrix("a.txt", &A, &N);
        read_matrix("b.txt", &B, &N);
        
        C = (int*)malloc(N * N * sizeof(int));

        if (N % size != 0) {
            printf("Uyari: Matris boyutu (%d), islemci sayisina (%d) tam bolunemiyor.\n", N, size);
            printf("Bu temel implementasyon tam bolunebilirligi varsayar.\n");
            MPI_Abort(MPI_COMM_WORLD, 1);
        }
    }

    // Master, matris boyutunu (N) tum process'lere bildirir
    MPI_Bcast(&N, 1, MPI_INT, 0, MPI_COMM_WORLD);

    // Diger process'ler B matrisi icin bellek ayirir (Cunku Bcast ile alacaklar)
    if (rank != 0) {
        B = (int*)malloc(N * N * sizeof(int));
    }

    // B matrisinin tamamini tum islemcilere kopyala (Yayinla)
    MPI_Bcast(B, N * N, MPI_INT, 0, MPI_COMM_WORLD);

    // Her islemciye dusecek satir sayisini hesapla
    int local_rows = N / size;

    // Her islemcinin uzerinde calisacagi alt matrisler (local_A ve local_C) icin bellek ayir
    local_A = (int*)malloc(local_rows * N * sizeof(int));
    local_C = (int*)malloc(local_rows * N * sizeof(int));

    // Master'daki A matrisinin satirlarini tum islemcilere esit sekilde dagit
    MPI_Scatter(A, local_rows * N, MPI_INT, local_A, local_rows * N, MPI_INT, 0, MPI_COMM_WORLD);

    // --- PARALEL HESAPLAMA BASLANGICI ---
    MPI_Barrier(MPI_COMM_WORLD); // Tum process'lerin ayni anda baslamasi icin senkronizasyon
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
    // --- PARALEL HESAPLAMA BITISI ---

    // Islemcilerdeki parcalanmis sonuc matrislerini (local_C) Master'da (C) birlestir
    MPI_Gather(local_C, local_rows * N, MPI_INT, C, local_rows * N, MPI_INT, 0, MPI_COMM_WORLD);

    // Sadece Master sonuclari ve sureyi yazdirir
    if (rank == 0) {
        printf("Matris boyutu: %dx%d\n", N, N);
        printf("Kullanilan Islemci (Core) Sayisi: %d\n", size);
        printf("Hesaplama Suresi: %f saniye\n", end_time - start_time);
        
        // Cikti kontrolu icin (sadece kucuk matrislerde aktif edin, buyuklerde terminali kilitler)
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

    // Bellek temizligi
    free(local_A);
    free(local_C);
    free(B);
    if (rank == 0) {
        free(A);
        free(C);
    }

    MPI_Finalize();
    return 0;
}