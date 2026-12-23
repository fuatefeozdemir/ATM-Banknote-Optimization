# ATM ve Otomatlar İçin Banknot Dağıtım ve Para Üstü Optimizasyonu
Gazi Üniversitesi · Teknoloji Fakültesi · Bilgisayar Mühendisliği  
BMT317 Algoritmalar · 2026–2027 dönem projesi

## 1. Problem ve sonuç

Bir ATM'de 50 ve 20 TL kaldığında 60 TL çekmek isteyen bir müşteri üç adet 20 TL alabilir. En büyük kupürü önce seçen Greedy, 50 TL'den kalan 10 TL'yi tamamlayamaz. Otomatta aynı sorun, alınan ödeme ile ürün fiyatı arasındaki farkı iade ederken ortaya çıkar. Uygulama kullanıcıdan doğrudan ödenecek tutarı alır.

Çalışma iki soruyu inceler. Greedy, ödenebilir işlemlerin kaçını reddeder? Her iki yöntem ödeme yapabildiğinde Greedy kaç fazla parça kullanır? Sınırlı profilde 50.000 isteğin 16.359'u ilk sorunun önemini gösterdi. Beş profilde ödeme başarısı ve işlem sayıları karşılaştırıldı.

## 2. Model ve yöntem

Pozitif tamsayı kupür değeri vᵢ, eldeki adet sᵢ, verilecek adet xᵢ ve istenen tutar T olsun. Amaç Σxᵢ değerini en aza indirirken Σvᵢxᵢ = T ve 0 ≤ xᵢ ≤ sᵢ koşullarını sağlamaktır. Sınırsız modelde stok üst sınırı kaldırılır. Tutar 1–100.000 tam TL, kupürler 5, 10, 20, 50, 100 ve 200 TL’dir. Yalnızca farklı para türleri deneyinde 1, 4, 6 ve 9 değerleri kullanılır. Her kupürün stoğu 0 ile 100 arasında ayarlanır. Kuruş ve fiziksel cihaz iletişimi kapsam dışındadır.

### Böl ve yönet

Quick Sort ilk, orta ve son elemanın ortancasını pivot alır. Üç bölgeli bölümleme pivotla eşit elemanları tekrar işlemez. Yalnızca küçük bölüme özyineleme uygulanır. Ortanca seçimi kötü pivot riskini azaltır, en kötü durum karesel kalır. Binary Search sıralı dizinin yarısını her adımda eler. Greedy azalan kupürlerin negatif değerlerinde ilk uygun konumu bulur. Toplu ölçümde Quick Sort istekleri tutara göre sıralar. Binary Search her istek tutarını bu dizide arar.

### Açgözlü dağıtım

Büyükten küçüğe her v için kalan tutarın v'ye tamsayı bölümünü, sınırlı stokta ise bu değer ile stoktan küçük olanı al. Kalan sıfırsa toplam doğrudur. Greedy verdiği kararı geri almadığı için ret, olanaksızlık kanıtı sayılmaz. Örneğin 50 ve 20 TL ile 60 TL hedefinde Greedy 50 TL seçince kalan 10 TL tamamlanamaz.

### Dinamik programlama ve doğruluk

Kullanılabilir kupürlerin EBOB'u g, hedefi bölmüyorsa her olası toplam g'nin katı olduğundan ödeme imkânsızdır. Aksi durumda hedef ve kupürler g'ye bölünür. Bu işlem adetleri değiştirmez.

Sınırsız modelde D[0]=0, diğer durumlar başlangıçta sonsuzdur. Artan a için D[a] = min(D[a−v]+1) bağıntısı, a'yı aşmayan ölçekli değerler üzerinde uygulanır. Her çözümün bir son kupürü vardır. Bu kupür çıkarılınca kalan daha küçük hedefin en iyi çözümü kullanılabilir. Son seçimi tutan parent dizisi sıfıra kadar izlenir.

Sınırlı modelde en fazla kullanılabilecek adet min(sᵢ, ⌊T/vᵢ⌋) olur. Örneğin 13 adet, 1+2+4+6 paketlerine ayrılır. Bir sonraki paket önceki toplamın bir fazlasını aşmadığı için 0'dan 13'e her adet temsil edilir. Her paketin ağırlığı qvᵢ/g, maliyeti q'dur. Azalan hedef sırası aynı paketin aynı turda tekrar kullanımını engeller. Her adımda paketi almama ve alma seçeneklerinin küçüğü tutulur. Son paket işlendiğinde tüm geçerli kombinasyonlar kapsanır. Her paketin karar satırı tersten okunarak stok sınırını aşmayan döküm elde edilir.

### Geri İzleme ve Dal ve Sınır

İki yöntem de kupürleri büyükten küçüğe işler ve her kupür için alınabilecek en büyük adetten sıfıra doğru dener. Kalan stokun toplamı yetersizse veya kalan tutar sonraki kupürlerin EBOB’una bölünmüyorsa dal elenir. Geri İzleme ilk tam ödemede durur. 60 TL örneğinde 50 TL seçiminden geri dönerek üç adet 20 TL bulur.

Dal ve Sınır en iyi tam çözümü saklar. Kalan R tutarı için en büyük sonraki kupür v ise en az ⌈R/v⌉ banknot gerekir. Bu sayı kullanılan adede eklenince mevcut en iyi sonucu iyileştiremiyorsa dal elenir. Daha küçük kupürlere geçmek bu alt sınırı düşürmez. Böylece tamamlanan arama minimumu verir. İki yöntemde de 50.000 düğümü aşan arama belirsiz sayılır ve ödeme kararı sınırlı DP’ye bırakılır.

Kupür başına denenebilecek adet sayısı en çok b, kupür sayısı k ise her iki aramanın sınırsız bütçede en kötü süresi O(k² + k log(V+1) + k b^k), ek alanı O(k) olur. Burada b en az 2 alınır. Bu sınır çözümü kopyalama, sıralama ve stok eşleştirme maliyetlerini içerir.

### ATM karşılaştırması

Dört yöntem aynı başlangıç stoğunu kullanır. Tam ödeme başarısızsa Greedy kararları ayrı bir denemede izlenir. Deneme banknotları stoktan düşmez. Mevcut stok modunda yalnızca sınırlı DP çözümü stoktan düşülür. Arayüzde tek stok kullanılır. Sınırsız çözüm yalnızca bağımsız algoritma testlerinde kullanılır.

## 3. Karmaşıklık

k kupür, N işlem, A=T/g, P toplam paket sayısıdır. P, kupür başına kullanılabilir adedin logaritmasıyla büyür. A sayısal hedef olduğundan DP sözde polinom zamanda çalışır. Tabloda doğrulama maliyeti ayrıca verilmiştir.

| İşlem | Zaman | Ek bellek |
|---|---|---|
| Girdi ve tekrar kontrolü | O(k²) | O(1) |
| Quick Sort, n eleman | Ortalama O(n log n), kötü O(n²) | O(log n) çağrı yığını |
| İkili arama ve sınırlar | O(log n), sonuç kopyalama ayrıca O(r) | O(1), kopya hariç |
| Greedy, iki stok türü | Ortalama O(k log k), kötü O(k²) | O(k) |
| EBOB, en büyük kupür V | O(k log(V+1)) | O(1) |
| Sınırsız DP | O(kA) | O(A+k) |
| Sınırlı DP | O(PA+A+k) | O(PA+A+k) |
| Toplu deney | O(N(Cg+Cd)+N log N) ortalama | O(N) kayıt ve tek çözüm belleği |

Cg ve Cd doğrulama dahil yöntem maliyetleridir. Sınırlı DP'de tek boyutlu maliyet dizisinin yanında P×(A+1) karar baytı tutulur.

## 4. Deney düzeni

Windows x64, Intel Core i9-11900F, CLion 2024.2.2 MinGW GCC 13.1, C++20, Ninja, Release -O3. Her profil ve boyut üç kez aynı seed 42 ile ölçüldü. Süreler üç tekrarın sütun bazında ortancasıdır. std::mt19937 çıktısından 5 × (1 + çıktı mod 200) TL üretildi. Her boyut aynı 50.000 satırlık dizinin başını kullanır. Her istekte dört yönteme aynı başlangıç stoğu verilir. Bu deneyde stok tüketilmez. Sıra Greedy, DP, Geri İzleme ve Dal ve Sınır şeklindedir. Sıra etkisi ve işletim sistemi yükü ölçümü etkileyebilir.

| Profil | Başlangıç kupürü × adet |
|---|---|
| 0 Standart | 200×50, 100×60, 50×70, 20×80, 10×90, 5×100 |
| 1 Eksik | 50×40, 20×80 |
| 2 Sınırlı | 200×2, 100×1, 50×4, 20×9, 10×0, 5×1 |
| 3 Son banknotlar | 50×1, 20×2 |
| 4 Küçük kupürler | 20×20, 10×20, 5×20 |

Tabloda belirtilmeyen kupürlerin stoğu sıfırdır.

steady_clock ile tekil çözüm süreleri toplanır. Quick Sort bir kayıt dizisini tutara göre sıralar. Binary Search her kayıt için bir başarılı arama yapar. Çizim ve CSV yazımı süreye dahil değildir. Bellek, tek çağrıda gözlenen en yüksek vektör kapasitesi toplamıdır. Çıktıyı içerir, işletim sistemi süreç belleğini, ayırıcı ek yükünü ve çağrı yığınını kapsamaz.

Başarı oranı başarılı ödemelerin tüm isteklere oranıdır. Greedy için en az banknot oranı, DP ile ödenebilen istekler içinde Greedy tarafından aynı minimum adetle ödenenlerin payıdır.

## 5. Bulgular

### Sınırlı profil için zamanlar (ms)

| N | Greedy | DP | Quick Sort | N arama |
|---:|---:|---:|---:|---:|
| 100 | 0,0150 | 0,2168 | 0,0051 | 0,0036 |
| 1000 | 0,1481 | 1,7865 | 0,0490 | 0,0242 |
| 5000 | 0,7057 | 7,9999 | 0,2541 | 0,0941 |
| 10000 | 1,4098 | 15,6013 | 0,4769 | 0,1907 |
| 50000 | 7,0627 | 78,8048 | 2,4130 | 1,0284 |

### 50.000 istekte çözüm kalitesi

| Profil | Greedy başarı | DP başarı | Haksız ret | Ret % | Ortak adet G / DP | Sapma % | Bellek G / DP (B) |
|---|---:|---:|---:|---:|---:|---:|---:|
| Standart | 50000 | 50000 | 0 | 0,00 | 4,73 / 4,73 | 0,00 | 48 / 8856 |
| Eksik | 15094 | 24466 | 9372 | 38,31 | 10,93 / 10,93 | 0,00 | 48 / 2351 |
| Sınırlı | 25860 | 42219 | 16359 | 38,75 | 5,57 / 5,57 | 0,00 | 48 / 4251 |
| Son banknotlar | 1208 | 1208 | 0 | 0,00 | 1,85 / 1,85 | 0,00 | 48 / 1255 |
| Küçük kupürler | 34998 | 34998 | 0 | 0,00 | 22,19 / 22,19 | 0,00 | 48 / 5055 |

Haksız ret oranı, yalnızca DP'nin ödeyebildiği istekler içinde Greedy'nin reddettiği paydır. Sapma, ortak başarıların her birinde 100 × (G−DP)/DP hesaplanarak ortalanır. Payda sıfırsa CSV'deki 0 bir yer tutucudur. Başarı sayısıyla birlikte okunmalıdır.

Sınırlı kasada Greedy başarılı işlemlerde ortalama 5,57 banknot, DP 6,36 banknot kullanmıştır. İki yöntemin de ödeyebildiği işlemlerde ortalamalar 5,57’dir. Greedy’nin daha düşük genel ortalaması bazı istekleri reddetmesinden kaynaklanır.

Tutar aralığı ve stok sabitken N arttıkça çözücülerin toplam işi yaklaşık doğrusal artar. Kayıtların belleği N ile büyür. Tek ödeme DP tablosunun boyutunu A ve P belirler. Daha büyük tutarlar ayrıca denenmeden bu sonuçlar yüksek tutarlara genellenemez. En fazla 200 farklı istek tutarı bulunduğu için üç yönlü bölümleme çok sayıda eşit anahtardan yararlanır.

### Dört yöntemli ek deney

deneyler/dort_yontem.csv dosyası sınırlı profilde seed 42 ile yapılan tek Release koşusudur. Önceki üç tekrarlı deneyden ayrı değerlendirilmiştir. 50.000 istek için sonuçlar aşağıdadır.

| Yöntem | Tam ödeme | Minimum adetle ödeme | Toplam ms | Tepe vektör belleği (B) |
|---|---:|---:|---:|---:|
| Greedy | 25860 | 25860 | 6,68 | 48 |
| Geri İzleme | 42219 | 42219 | 20,86 | 172 |
| Dal ve Sınır | 42219 | 42219 | 21,06 | 172 |
| DP | 42219 | 42219 | 72,27 | 4251 |

### Farklı para türleri

TL kupürlerinde Greedy bir tutarı ödeyebildiğinde bütün deneylerde minimum adedi buldu. Bu sonucun para türüne bağlı olup olmadığını görmek için iki deneme profili eklendi. Her değerden 100 adet vardır. Tutarlar aynı 50.000 satırlık dizidendir (seed 42).

| Para türleri | Yöntem | Tam ödeme | Minimum adetle ödeme | Ortalama adet |
|---|---|---:|---:|---:|
| 1, 4, 6, 9 | Greedy | 50000 | 38484 | 57,48 |
| 1, 4, 6, 9 | Geri İzleme | 50000 | 38484 | 57,48 |
| 1, 4, 6, 9 | Dal ve Sınır | 50000 | 50000 | 57,14 |
| 1, 4, 6, 9 | DP | 50000 | 50000 | 57,14 |
| 4, 6, 9 | Greedy | 16638 | 16638 | 57,54 |
| 4, 6, 9 | Geri İzleme, Dal ve Sınır, DP | 49756 | 49756 | 57,41 |

1, 4, 6 ve 9 ile 8 ödenirken Greedy ve Geri İzleme 6+1+1 (3 adet), Dal ve Sınır ile DP 4+4 (2 adet) verir. Geri İzleme ilk çözümde durduğu için isteklerin %23,03’ünde minimumu kaçırmıştır. Demek ki TL profillerinde yöntemlerin aynı adedi vermesi algoritmaların değil, para türlerinin özelliğidir.

### İşlem sayaçları

Greedy dağıtım döngüsünde kontrol edilen kupürleri sayar. DP her aday kontrolünü ve daha iyi maliyet bulunduğunda yapılan tablo güncellemesini sayar. Geri İzleme ziyaret edilen düğümleri ve çözüm bulmadan geri dönülen çocuk dalları sayar. Dal ve Sınır yalnızca maliyet alt sınırı nedeniyle denenmeyen doğrudan çocukları budama sayısına ekler. Kapasite ve EBOB kontrolleri bu sayaca dahil değildir. Quick Sort karşılaştırıcı çağrılarını ve farklı konumlar arasındaki takasları, Binary Search ise kontrol edilen orta noktaları sayar.

Sınırlı profilde 50.000 istekte Geri İzleme 252.234 düğüm ziyaret etti ve 31.117 geri dönüş yaptı. Dal ve Sınır 146.437 dalı budamasına rağmen 281.309 düğüm ziyaret etti. Geri İzleme ilk çözümle dururken Dal ve Sınır daha iyi çözüm kalmadığını da denetler. Yöntemlerin iş birimleri farklı olduğundan tek bir sayaca bakarak hız kıyaslanamaz.

## 6. Doğrulama ve sınırlamalar

3, 9 ve 7 TL ile 64 stok düzeni, 60 tutar ve iki stok modunda 7.680 durum sınandı. İki aramanın ödenebilirliği ve Dal ve Sınır adedi DP ile karşılaştırıldı. Kupür toplamları ve stok sınırları denetlendi.

6 ve 10 değerli kupürlerde 7×9 stok çifti ve 90 hedef için 5.670 karşılaştırmada tüm olası adetler sayılarak DP'nin sonucu denetlendi. Ek motor testlerinde kullanılan karma, stok dengeleme ve kuyruk deneyleri ATM arayüzünün ve ana karşılaştırmanın dışında tutuldu. Sabit senaryolar, sanal ödeme, reddedilen işlemde stok korunumu, tekrarlı sıralama anahtarları ve arama sınırları da sınandı. Debug ve Release altında iki CTest hedefi geçti.

Temel algoritmalar src/algorithms altında açıkça kodlandı. std::vector depolama, std::swap eleman değişimi, std::chrono süre, std::mt19937 tekrarlanabilir veri ve std::async arayüzü bekletmeden deney çalıştırmak için kullanılır. GLFW ve OpenGL pencere ile çizimi, Dear ImGui ve ImPlot kullanıcı etkileşimi ile grafikleri sağlar. Yazılım eğitim amaçlıdır.

## 7. Sonuç ve kaynaklar

Ödenebilir bir talebi kaçırmanın önemli olduğu sınırlı kasalarda minimum DP tercih edilmelidir. Standart profil gibi ölçülen kalite farkının sıfır olduğu koşullarda Greedy daha düşük işlem maliyeti sunar. Greedy sonucunun geçerli olması tek başına en az adedi kanıtlamaz.

- Gazi Üniversitesi BMT317 Algoritmalar Dönem Projesi Yönergesi, 2026–2027, bölümler 5–7.
- [Deney girdileri](deneyler/istekler.csv), [sınırlı profil](deneyler/profil2.csv), [tükenme eğrisi](deneyler/life_test.csv).
- [Çözüm algoritmaları](src/algorithms), [deney üretimi](src/engine/BenchmarkRunner.cpp), [testler](tests).

Geliştirme ve rapor hazırlığında yapay zekâ desteği kullanıldı. Kodun ve deneylerin dersin öğrenci katkısı koşuluna uygunluğu teslim öncesinde değerlendirilmelidir.
