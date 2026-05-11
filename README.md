---

```markdown
# MPI ile Paralel Matris-Matris Çarpımı ve Çoklu Dil Analizi

## 👥 Grup Üyeleri
* **Emir Söylemez** - 414356
* **Gamze Kızıl** - 413435
* **Kübra Atlan** - 416538

---

## 🚀 Proje Hakkında (Ne İş Yapar?)
Bu proje, Message Passing Interface (MPI) kullanılarak C (düşük seviyeli) ve Python (yüksek seviyeli) dillerinde paralel dağıtık matris çarpımı ($C = A \times B$) gerçekleştirmektedir. 

Projenin temel amacı, karmaşık matematiksel işlemlerin farklı donanım mimarileri ve farklı programlama dilleri üzerindeki **Hızlanma (Speedup)** ve **Verimlilik (Efficiency)** metriklerini analiz etmektir. Program, önceden oluşturulmuş `a.txt` ve `b.txt` dosyalarından matris verilerini okur, hesaplama yükünü işlemcilere dağıtır ve sonucu ana (master) işlemcide birleştirir.

## ⚠️ Önemli: Bölünebilirlik Kuralı
**Kritik Kısıtlama:** Kodun dağıtık hesaplama yapısı (Scatter/Gather protokolleri) gereği, eşit yük dağılımı sağlanabilmesi için matris boyutu olan **N** değerinin, çalıştırılan **işlemci/çekirdek sayısına (P) tam bölünmesi zorunludur** ($N \pmod{P} == 0$). 
Eğer tam bölünemeyen bir işlemci sayısı girilirse, program yük dengelemesi hatasını (segmentation fault vb.) önlemek adına güvenli bir şekilde `MPI_Abort` komutu ile kendini sonlandıracaktır.

---

## 💻 Kurulum ve Çalıştırma Adımları

### 1. Dosyaları Edinme (Projeyi Çekme)
Kodları bilgisayarınıza almak için terminalinizde repoyu klonlayabilir veya ilgili arşiv dosyasını dizine çıkartabilirsiniz:
```bash
git clone <repo-url>
cd <proje-klasoru>

```

### 2. C Kodunu Derleme ve Çalıştırma (OpenMPI)

C kodu yüksek performanslı derleme gerektirir. Terminalde şu adımları izleyin:

```bash
# Kodu derleme
mpicc -o main main.c

# Kodu çalıştırma (Örnek: 2 işlemci ile)
mpirun -np 2 ./main

```

### 3. Python Kodunu Kurma ve Çalıştırma (mpi4py)

Python ortamı için izole bir sanal ortam (virtual environment) kullanılması şiddetle önerilir. Sırasıyla şu adımları izleyiniz:

```bash
# Sanal ortam oluşturma
python3 -m venv myenv

# Sanal ortamı aktif etme
source myenv/bin/activate

# Gerekli kütüphanelerin kurulumu
pip install mpi4py numpy

# Kodu 1 işlemci ile çalıştırma
mpirun -np 1 python3 main.py

# Kodu 16 işlemci ile çalıştırma
# Not: Cihazınızda 16 mantıksal çekirdek yoksa komuta '--oversubscribe' flag'i eklemelisiniz.
mpirun -np 16 python3 main.py

# İşlemler bitince sanal ortamdan çıkış
deactivate

```

---

##  Kodların Algoritma Tasarımı ve Anlatımı

Hem C hem de Python kodları performans kıyası yapılabilmesi adına birebir aynı paralel algoritma adımları ile tasarlanmıştır:

1. **Okuma (Master Process):** `Rank 0` olarak adlandırılan ana işlemci, test dosyalarını okuyarak $A$ ve $B$ matrislerini belleğe alır.
2. **Yayınlama (Broadcast - MPI_Bcast):** Matris çarpımında $A$'nın satırları $B$'nin tüm sütunlarıyla çarpılmak zorunda olduğu için, Master işlemci $N$ değerini ve $B$ matrisinin **tamamını** ağdaki diğer tüm işlemcilere kopyalar.
3. **Dağıtma (Scatter - MPI_Scatter):** Master işlemci, elindeki büyük $A$ matrisini eşit parçalara (satırlara) böler. Her işlemciye düşecek yük `local_rows = N / size` formülüyle hesaplanır ve parçalanan bu alt satırlar ilgili işlemcilere gönderilir.
4. **Hesaplama (Senkronizasyon):** Tüm işlemciler `MPI_Barrier` ile bekletilip aynı anda süreyi başlatır. Her işlemci, kendisine düşen $A$ satırları (`local_A`) ile kopyasını aldığı tam $B$ matrisini çarparak kendi yerel sonuç matrisini (`local_C`) hesaplar.
5. **Toplama (Gather - MPI_Gather):** Hesaplamalar bitince `MPI_Barrier` ile süre durdurulur. İşlemcilerdeki parçalı sonuçlar (`local_C`), Master işlemcideki ana $C$ matrisinde sırasıyla birleştirilir ve terminale performans metrikleri (Süre, P Sayısı) yazdırılır.

```
