# MPI ile Paralel Matris-Matris Çarpımı ve Çoklu Dil Analizi

## 👥 Grup Üyeleri
- **Emir Söylemez** - 414356
- **Gamze Kızıl** - 413435
- **Kübra Atlan** - 416538

## 👨‍🏫 Danışman
- **Arş. Gör. Zafer Yavuz**

---

## 🚀 Proje Hakkında (Ne İş Yapar?)

Bu proje, Message Passing Interface (MPI) kullanılarak C (düşük seviyeli) ve Python (yüksek seviyeli) dillerinde paralel dağıtık matris çarpımı işlemini gerçekleştirir.

\[
C = A * B
\]

Projenin temel amacı, karmaşık matematiksel işlemlerin farklı donanım mimarileri ve farklı programlama dilleri üzerindeki **Hızlanma (Speedup)** ve **Verimlilik (Efficiency)** metriklerini analiz etmektir.

Program:

- Önceden oluşturulmuş `a.txt` ve `b.txt` dosyalarından matrisleri okur,
- Hesaplama yükünü işlemcilere dağıtır,
- Sonuçları ana işlemcide (master process) birleştirir.

---

## ⚠️ Önemli: Bölünebilirlik Kuralı

**Kritik Kısıtlama:**  
Kodun dağıtık hesaplama yapısı (`Scatter/Gather`) gereği, eşit yük dağılımı sağlanabilmesi için matris boyutu olan **N** değerinin, çalıştırılan işlemci/çekirdek sayısına (**P**) tam bölünmesi gerekir.

\[
N mod P = 0
\]

Aksi durumda program, yük dengelemesi problemlerini (`segmentation fault` vb.) önlemek amacıyla güvenli şekilde `MPI_Abort` çağrısı ile sonlandırılır.

---

# 💻 Kurulum ve Çalıştırma Adımları

## 1. Projeyi İndirme

```bash
git clone https://github.com/emirsz/ParalelBilgisayarMatrisCarpim
cd <proje-klasoru>
```

---

## 2. C Kodunu Derleme ve Çalıştırma (OpenMPI)

```bash
# Kodu derleme
mpicc -o main main.c

# 2 işlemci ile çalıştırma
mpirun -np 2 ./main
```

---

## 3. Python Kodunu Kurma ve Çalıştırma (mpi4py)

İzole bir sanal ortam kullanılması önerilir.

```bash
# Sanal ortam oluşturma
python3 -m venv myenv

# Sanal ortamı aktif etme
source myenv/bin/activate

# Gerekli paketlerin kurulumu
pip install mpi4py numpy

# 1 işlemci ile çalıştırma
mpirun -np 1 python3 main.py

# 16 işlemci ile çalıştırma
# Eğer cihazınızda yeterli mantıksal çekirdek yoksa
# '--oversubscribe' parametresini ekleyin.
mpirun -np 16 python3 main.py

# Sanal ortamdan çıkış
deactivate
```

---

# 🧠 Algoritma Tasarımı

Hem C hem de Python sürümleri, performans kıyaslaması yapılabilmesi için aynı paralel algoritma mantığıyla tasarlanmıştır.

## 1. Okuma (Master Process)

`Rank 0` olarak adlandırılan ana işlemci:

- `a.txt`
- `b.txt`

dosyalarını okuyarak \(A\) ve \(B\) matrislerini belleğe yükler.

---

## 2. Yayınlama (Broadcast - MPI_Bcast)

Matris çarpımında \(A\)'nın satırları, \(B\)'nin tüm sütunlarıyla çarpılacağı için:

- `N` değeri
- `B` matrisinin tamamı

tüm işlemcilere gönderilir.

---

## 3. Dağıtma (Scatter - MPI_Scatter)

Ana işlemci, büyük \(A\) matrisini eşit satır bloklarına böler.

Her işlemci için düşen satır sayısı:

\[
local\_rows = \frac{N}{size}
\]

formülü ile hesaplanır.

---

## 4. Hesaplama

Tüm işlemciler `MPI_Barrier` ile senkronize edilir ve süre ölçümü başlatılır.

Her işlemci:

- Kendisine ait `local_A`
- Yayınlanan tam `B` matrisi

ile yerel sonuç matrisi `local_C`’yi hesaplar.

---

## 5. Toplama (Gather - MPI_Gather)

Hesaplama tamamlandıktan sonra:

- İşlemciler tekrar senkronize edilir,
- `local_C` parçaları ana işlemcide birleştirilir,
- Sonuç matrisi \(C\) elde edilir.

Program sonunda:

- Çalışma süresi
- İşlemci sayısı
- Performans çıktıları

terminalde gösterilir.
