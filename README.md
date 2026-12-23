# BMT317 · ATM ve otomat optimizasyonu

CLion'da bu klasörü proje olarak açın. Üst araç çubuğundan **ATM_Banknot_Optimizasyonu** hedefini seçip **Shift+F10** ile çalıştırın. checks ve engine_checks konsol testleridir. İlk yapılandırma CMake FetchContent ile GLFW 3.4, Dear ImGui 1.90.9 ve ImPlot 0.16 indirir. C++20 derleyicisi, OpenGL 3.0 ve CMake 3.24+ gerekir.

- [Proje raporu](RAPOR.md)
- [Deney verileri](deneyler)

## Kullanım

Uygulama Windows çalışma alanına sığan büyütülmüş bir pencerede açılır. Ana ekranda hazır tutar seçin veya rakamları girip Enter ile onaylayın. **Stok ayarları** ile profili ve adetleri değiştirin. Stok oturum boyunca tutulur.

Sonuç ekranı Greedy, Backtracking, Branch and Bound ve Dynamic Programming yöntemlerini aynı stokta karşılaştırır. Quick Sort satırı sıralı kupürleri, Binary Search satırı aramanın kontrol ettiği değerleri gösterir. Mevcut stokta tükenen kupürler aramadan önce çıkarılır. Mavi kontrol edilen kupürü, gri elenen aralığı, yeşil bulunan başlangıç kupürünü gösterir. Greedy tutarı tamamlayamazsa denediği kupürler ret durumuyla gösterilir. Yalnızca başarılı minimum DP ödemesi stoktan bir kez düşer. **Yeni çekim** tutar girişine döner.

**Otomatik çekim testi** düğmesine basıp çekim sayısını seçin. Testlerde başlangıç değeri (seed) 42 olarak sabittir. Aynı çekim sayısıyla her çalıştırmada aynı tutarlar aynı sırayla üretilir. **Testi başlat** düğmesi 5–1.000 TL arasında 5 TL’nin katlarından oluşan rastgele talepler üretir. Tek çekim alanındaki tutar kullanılmaz. Dört yöntem her isteği aynı güncel stokla değerlendirir. Önceki ödemeler kasadan düşülmüşse kalan adetler kullanılır. Otomatik çekim testinde hiçbir ödeme kasayı değiştirmez. **Sonuç özeti** listesinden bellek, işlem sayıları veya tek bir grafik seçilebilir. Özet seçilen sayıdaki istekleri, grafikler aynı dizinin daha küçük örneklerini de gösterir. **Para çekmeye dön** ile tutar girişine dönülür. Quick Sort istekleri tutara göre sıralar, Binary Search her tutarı sıralı kayıtlarda arar. **CSV Dışa Aktar** sonuçları çalışma dizinindeki benchmark.csv dosyasına kaydeder.

## Banknotlar

Kupürler ImGui çizim araçlarıyla gösterilir. Büyük rakam TL değerini, sağ alttaki × işareti o kupürün adedini belirtir. Gösterim için resim dosyası veya ağ bağlantısı gerekmez.

CSV dosyasındaki sapma yüzdesi (adet − DP adedi) / DP adedi × 100 ile hesaplanır. Ret durumunda sapma hesaplanmaz. Bellek sütunu çözücünün izlediği vektör kapasitesini bayt olarak gösterir. Tekil süreler mikrosaniyedir.

## İki arama yöntemi

Backtracking başarısız seçimden geri döner ve ilk tam ödemede durur. Branch and Bound daha iyi sonuç verebilecek dalları araştırır. İki yöntemde de 50.000 düğüm sınırına ulaşılması belirsiz sonuç olarak gösterilir.

## Örneklerle algoritma seçimi

**50 ve 20 TL ile 60 TL.** Greedy ilk uygun büyük değeri alır. 50 TL alınca kalan 10 TL için seçenek kalmaz. Minimum DP, üç adet 20 TL varsa öder. Greedy reddi bu durumda haksızdır.

**Son banknotlar.** 50 TL’den bir, 20 TL’den iki adet var. 60 TL ödenemez. 90 TL için üç banknotun tamamı kullanılır.

**Sadece küçük kupürler.** 5, 10 ve 20 TL’den yirmişer adet bulunur. 385 TL çekildiğinde 19 adet 20 TL ve bir adet 5 TL gerekir.

**Sınırlı ve sınırsız stok.** İki tane 20 ve bir tane 50 varsa 60 TL ödenemez. Sınırsız model aynı kupür değerleriyle 20 TL'yi üç kez kullanabilir. Sınırlı DP stokları paketleyip her paketi en fazla bir kez kullanır. Geri izleme hangi paketlerin seçildiğini gösterir.

**Farklı para türleri.** Stok ayarlarındaki “Deneme: 1, 4, 6 ve 9” profilinde 8 çekildiğinde Greedy ve Backtracking 3 adet, Branch and Bound ve Dynamic Programming 2 adet verir. “Deneme: 4, 6 ve 9” profilinde Greedy 8’i ödeyemez, diğerleri 4+4 bulur.

**Seçim.** Minimum adet veya ödenebilirliğin kesin belirlenmesi gerektiğinde minimum DP uygundur. Yalnızca hız öncelikliyse ve kupür yapısında kalite kaybı kabul edilebiliyorsa Greedy düşünülebilir. Greedy reddinde DP denemek haksız retleri önler, fakat Greedy'nin fazla banknot verdiği başarılı işlemleri düzeltmez.

## Deneyleri yeniden üretme

CLion için MinGW ve Ninja kullanıldı. IDE'de performans ölçümü için Settings → Build, Execution, Deployment → CMake altında Release profili kullanılabilir. Aşağıdaki komutlar CMake, Ninja ve g++ PATH'teyken PowerShell'de proje kökünden çalışır. Ayrı çıktı klasörü kayıtlı ölçümleri korur.

```powershell
cmake -S . -B build-deney -G Ninja -DCMAKE_BUILD_TYPE=Release -DKASA_GUI=OFF
cmake --build build-deney
ctest --test-dir build-deney --output-on-failure
Push-Location build-deney
./engine_checks.exe --experiments
Pop-Location
```

Arayüzlü derleme için ayrı klasörde KASA_GUI=ON kullanılır. ATM_Banknot_Optimizasyonu --smoke gizli pencerede tek çekimi ve toplu denemeyi, banknot çizimlerini ve 500 TL çekiminin stok etkisini denetler. Başarı çıktısı Panels mask 31 status 0 olur.

## CSV sözlüğü

- istekler.csv içindeki id sıra numarası, tl ödeme tutarıdır. Her deney ilk N satırı kullanır.
- profil0–4 dosyaları standart, eksik, sınırlı, son banknotlar ve küçük kupür stoklarını sırayla temsil eder. Her dosya beş boyutluk üç tekrar içerir. Her beş satır bir tekrardır. bench_test.csv sınırlı profil için ek test koşusudur.
- n ve seed deney ayarlarıdır. *_us toplam mikrosaniye, *_peak_B bir çağrıdaki en yüksek vektör kapasitesi, *_avg ilgili yöntemin başarılı işlemlerindeki ortalama adettir.
- greedy_ok ve dp_ok başarı sayılarını, both ortak başarıyı, common_g ve common_dp ortak ödemelerin adet ortalamalarını verir. false_reject haksız ret sayısıdır. Oran formülleri rapordadır.
- Yeni CSV çıktılarında greedy_optimal, Greedy yönteminin minimum adetle ödediği istek sayısıdır. Yüzde hesabının paydası dp_ok değeridir.
- Arayüzden bağımsız ek motor testinin life_test.csv dosyası müşteri sonundaki kalan tutar yüzdelerini verir. İlk satır başlangıçtır. served ve first_reject sütunları nihai hizmet toplamını ve ilk ret sırasını her satırda tekrarlar. İlk ret sıfırsa henüz ret yoktur.



- Yeni CSV dosyalarında back ve branch sırasıyla Backtracking ve Branch and Bound ölçümleridir. ok tam ödeme, optimal DP ile aynı minimum adet, limit tamamlanamayan arama sayısıdır. Dört yöntemli örnek deney deneyler/dort_yontem.csv dosyasındadır.

Yeni CSV alanlarında bounded=1 mevcut stok, bounded=0 sınırsız denemedir. back_avg ve branch_avg başarılı işlemlerde ortalama adet, back_gap_pct ve branch_gap_pct minimuma göre ortalama yüzde farktır.

### İşlem sayaçları

Greedy dağıtım döngüsünde kontrol edilen kupürleri sayar. DP her aday kontrolünü ve daha iyi maliyet bulunduğunda yapılan tablo güncellemesini sayar. Backtracking ziyaret edilen düğümleri ve çözüm bulmadan geri dönülen çocuk dalları sayar. Branch and Bound yalnızca maliyet alt sınırı nedeniyle denenmeyen doğrudan çocukları budama sayısına ekler. Kapasite ve EBOB kontrolleri bu sayaca dahil değildir. Quick Sort karşılaştırıcı çağrılarını ve farklı konumlar arasındaki takasları, Binary Search ise kontrol edilen orta noktaları sayar.

