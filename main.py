from mpi4py import MPI
import numpy as np
import sys

def read_matrix(filename):
    try:
        with open(filename, 'r') as f:
            lines = f.readlines()
            N = int(lines[0].strip())
            matrix = np.zeros((N, N), dtype=np.int32)
            for i in range(N):
                matrix[i] = [int(x) for x in lines[i+1].split()]
        return N, matrix
    except FileNotFoundError:
        print(f"Hata: {filename} bulunamadı!")
        sys.exit(1)

comm = MPI.COMM_WORLD
rank = comm.Get_rank()
size = comm.Get_size()

N = 0
A = None
B = None
C_result = None

# Master process dosyaları okur
if rank == 0:
    N, A = read_matrix("a.txt")
    _, B = read_matrix("b.txt")
    C_result = np.zeros((N, N), dtype=np.int32)
    
    if N % size != 0:
        print(f"Hata: Matris boyutu ({N}) işlemci sayısına ({size}) tam bölünemiyor.")
        comm.Abort(1)
else:
    # Diğer process'ler B matrisi için bellek ayırmalıdır
    # N henüz bilinmediği için önce N'i yayınlayacağız
    pass

# N değerini (int) master'dan diğerlerine yayınla
N = comm.bcast(N, root=0)

# Diğer process'lerde B için yer aç
if rank != 0:
    B = np.zeros((N, N), dtype=np.int32)

# B matrisinin tamamını yayınla (Büyük harfli Bcast, numpy buffer kullanır = Hızlı)
comm.Bcast(B, root=0)

# Her işlemcinin alacağı satır sayısı
local_rows = N // size

# Local matrisler için bellek ayır
local_A = np.zeros((local_rows, N), dtype=np.int32)
local_C = np.zeros((local_rows, N), dtype=np.int32)

# A matrisini satır satır dağıt
comm.Scatter(A, local_A, root=0)

# --- PARALEL HESAPLAMA BAŞLANGICI ---
comm.Barrier()
start_time = MPI.Wtime()


for i in range(local_rows):
    for j in range(N):
        for k in range(N):
            local_C[i, j] += local_A[i, k] * B[k, j]



comm.Barrier()
end_time = MPI.Wtime()
# --- PARALEL HESAPLAMA BİTİŞİ ---

# Sonuçları Master'da topla
comm.Gather(local_C, C_result, root=0)

if rank == 0:
    print(f"Matris boyutu: {N}x{N}")
    print(f"Kullanılan İşlemci Sayısı: {size}")
    print(f"Hesaplama Süresi: {end_time - start_time:.6f} saniye")
    
    # Küçük testler için sonucu yazdır
    if N <= 16:
        print("\nSonuç Matrisi (C):")
        print(C_result)