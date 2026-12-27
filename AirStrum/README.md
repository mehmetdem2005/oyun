# AirStrum | Android • C++20

Ön kamera görüntüsü üzerinde perspektifli elektro gitar. Sap ekranın soluna, gövde sağına bakar. Bu klasör kendi Android Studio projesidir. Depo kökünde bulunan diğer oyunlardan bağımsızdır.

**Doğrulama sınırı** — Dağıtıma hazır sürüm iddiası yoktur. APK, cihaz çalışması, hareketten sese gecikme ve MP4 eşzamanlaması gerçek test gerektirir. Aşağıdaki komutlar test ve derleme tarifidir.

## Kurulumsuz derleme

[Google Colab'da APK derle](https://colab.research.google.com/github/mehmetdem2005/oyun/blob/airstrum-android/AirStrum/AirStrum.ipynb) bağlantısını açın. Ücretsiz CPU ortamında kod hücresini ▶ ile çalıştırın. SDK koşullarını okuyup kabul ediyorsanız istendiğinde **EVET** yazın. Başarı durumunda tarayıcı APK indirmeye başlar. Bu defter, dalın sonuna otomatik geçmek yerine denetlenebilir bir kaynak sürümüne sabitlenmiştir. Derleme için Google oturumu gerekir. Dosya tarayıcıda açılmazsa defteri GitHub'dan indirip Colab'a yükleyebilirsiniz.

## Kurulum

Android Studio Ladybug veya daha güncel, JDK 17, SDK 35, Build Tools 35.0.0, NDK 27.2.12479018 ve CMake 3.22.1 kullanın. SDK Manager içinden gerekli sürümleri ve lisansları kurun. Android Studio'da **AirStrum** klasörünü açın. İlk derlemede Gradle bağımlılıkları ve Google'ın [Hand Landmarker modeli](https://storage.googleapis.com/mediapipe-models/hand_landmarker/hand_landmarker/float16/1/hand_landmarker.task) indirilir. Uygulama kamera görüntülerini cihazda işler.

```sh
git clone --single-branch --branch airstrum-android https://github.com/mehmetdem2005/oyun.git
cd oyun/AirStrum
./gradlew :app:assembleDebug
adb install -r app/build/outputs/apk/debug/app-debug.apk
```

Windows'ta `gradlew.bat :app:assembleDebug` kullanın. Android 9+ ve OpenGL ES 3 gereklidir. Öncelikli hedef ARM64 telefondur. x86_64 için de yerel kitaplık derleme yapılandırması vardır. Kamera ve GPU desteği emülatöre göre değişir.

[GitHub Actions](https://github.com/mehmetdem2005/oyun/actions?query=branch%3Aairstrum-android) iş akışı dala push geldiğinde C++ testlerini, derlemeyi ve APK imza kontrolünü çalıştırmak üzere ayarlandı. Başarılı çalışmanın Artifacts bölümündeki AirStrum-Android arşivi debug imzalı APK içerir. Çalışma görünmüyorsa depo ayarlarında Actions yetkilerini kontrol edin. İş akışı varsayılan dalda yoksa elle başlatma düğmesi görünmeyebilir. Geçici CI anahtarı Play Store anahtarı değildir. Farklı imzayla kurulu uygulamanın üzerine güncelleme yapılamaz. Kaldırma işlemi yerel klipleri siler, önceden dışarı aktarın.

## İlk kullanım

1. Telefonu sabitleyin ve yatay çevirin. Işığı arkadan değil önden alın. Önce kayıt kapalıyken deneyin. Cihaz hoparlörünü veya kablolu çıkışı kullanın.
2. **Kur** menüsünde tel sayısını 1 yapın. Sol avuç solda, sağ başparmak ve işaret parmağı uçları birleşik olarak sağda dursun. Aradaki mesafe ekranın yaklaşık üçte biri olsun. 11 sabit analiz karesinin sonunda gitar kilitlenir. Sağ el pena noktası ve sol avuç referans alınır.
3. İki el görünüyor fakat kilit oluşmuyorsa **Hizala → El etiketlerini ters çevir** seçeneğini deneyin. Kalibrasyon kol hareketini izleyerek gitarı sürekli sürüklemez. Telefon yönü değişince yeniden kalibre edilir.
4. Sağ elin birleşik uçlarını manyetikler üzerinde telin bir tarafından diğerine geçirin. Dönüşte ses istemiyorsanız uçları ayırın. El kaybolduğunda eski noktadan yeni noktaya hayali çizgi çekilmez.
5. **AIRSTRUM** ile sayaçları açın. Sayaç alanına dokunarak sıfırlayın. Önce tek telde, sonra 6 telde deneyin. Üstten alta kalın Mi, La, Re, Sol, Si, ince Mi. Sol elin dört parmak ucu perde seçer. Aynı telde en yüksek perde kullanılır. Parmağı hafifçe enine oynatmak bend ve vibrato üretir. Fiziksel baskı ölçülmez.
6. **Rock / Metal / Blues** ton, gövde ve manyetik kombinasyonunu değiştirir. **Kur** menüsü tel sayısı, yarım ses cinsinden akort, göreli kalınlık, gövde, renk, efekt miktarı ve tempo içindir. Ayarlar yerel olarak kaydedilir. Zincir sırası sabittir.
7. **Ritim** beyaz hedefi tempoya göre ilerletir. Her vuruşun ±145 ms penceresinde doğru tele ilk isabet puan kazandırır. İlk tel en üstteki teldir. Kaçan vuruş seriyi keser.
8. **Kaydet** ile sahne ve motor çıkışını kaydedin. **Durdur → Klip** ile izleyin veya Android paylaşım menüsünü açın. Yön değişimi veya arka plana geçiş kaydı sonlandırır. Mikrofon kullanılmaz. H.264 ve AAC kodlayıcılarıyla uyumlu bir EGL yapılandırması gerekir. Uygulama dosyaları özel depoda kalır. Paylaşmadan önce görüntüde kimlerin olduğuna dikkat edin.

## Özelden genele kod yolu

| Katman | Dosya | İşlev |
|---|---|---|
| 1 | [audio.hpp](app/src/main/cpp/audio.hpp) | Tel rezonansı, olay kuyruğu, manyetik, amfi, kabin ve efektler |
| 2 | [play.hpp](app/src/main/cpp/play.hpp) | Perspektif, ters izdüşüm, kalibrasyon, perde ve pena, ritim |
| 3 | [scene.hpp](app/src/main/cpp/scene.hpp) | GLES 3 katı geometri, yüzey normalleri, ışık ve temas gölgeleri |
| 4 | [native.cpp](app/src/main/cpp/native.cpp) | Oboe, görüntü aktarımı, JNI ve kayıt tamponu |
| 5 | [Tracker.java](app/src/main/java/studio/airstrum/Tracker.java) | CameraX, MediaPipe, GPU ve CPU geçişi |
| 6 | [Studio.java](app/src/main/java/studio/airstrum/Studio.java) | Türkçe Android ekranı, izinler, menüler ve paylaşım |
| 7 | [Recorder.java](app/src/main/java/studio/airstrum/Recorder.java) | EGL kayıt yüzeyi, MediaCodec ve MediaMuxer |

## Ses ve görüntü yolları

Ses çağrısı içinde mutex, dosya erişimi, JNI veya dinamik bellek tahsisi bulunmaz. Android dokunma ve takip iş parçacıkları kısa bir durum kilidiyle sıraya girip tek üretici gibi olay kuyruğuna yazar. Ses tüketicisi bu kilidi almaz. AAudio düşük gecikme ve Exclusive ister. Cihazın sağladığı mod ekranda gösterilir. Tampon hedefi iki burst'tür. Ayrı PCM kuyruğu kayıt içindir. Bu kuyruk dolduğunda ses akışı beklemez, kayıt örneği kaybı sayılır.

CameraX 640×480 hedefler ve eski analiz karelerini biriktirmez. Gerçek boyut ve hız donanıma bağlıdır. Model, görüntünün aynalanmamış haliyle çalışır. Ekrana giden görüntü ile el koordinatları yatay çevrilir. Kırpma her iki yolda aynı merkez ölçeğini kullanır. Parmaklar gitarın yerel düzlemine ters izdüşürülür. Düzlemdeki iki ardışık örnek arasında geçilen teller yön sırasıyla tetiklenir. İlk ses hemen kuyruğa girer, diğerlerine en çok 14 ms göreli fark verilir. Bu işlem geçmiş bir görüntüdeki vuruşu zamanda geriye taşıyamaz. Kısa tahmin sadece görsel pena içindir.

Tek RGB kameradan mutlak Z elde edilmez. Avuç genişliği ve bilek mesafesi kalibre edilmiş el boyutuyla karşılaştırılır. El döndüğünde bu ölçü yanıltıcı olabilir. FOV ekran oranından türetilen sanal bir perspektiftir. Fiziksel lens kalibrasyonu, elin gitarı gerçekçi örtmesi ve ARCore dünya takibi yoktur. Önizleme analiz akışının hızına bağlıdır. Model sonuçları ve Android arayüzünde sıfır GC garantisi yoktur.

MP4 için aynı 3D sahne kodlayıcı yüzeyine tekrar çizilir. Görüntü zamanı monoton saatten, ses zamanı örnek sayısından gelir. Kodlama ve dosyaya yazma çizim iş parçacığında yürür. Uzun kayıtlarda saat kayması, cihaz ısınması ve ses örneği kaybını ölçün. Kayıt resim ve sesinin kusursuz eşzamanlı olduğu varsayılmamalıdır.

## Kontroller

```sh
g++ -std=c++20 -O2 test.cpp -o check && ./check
```

[test.cpp](test.cpp) temel frekansları, perde konumlarını, halka kuyruğu, izdüşüm dönüşünü, iki yönlü hızlı taramayı, takip kesintisini, titremeyi, kilidi, mesafe kapısını ve 96.000 örneklik ses çıkışını kontrol eder.

- Tek telde 100 bilinçli vuruş ve ayrı olarak 30 saniye hareketsiz bekleme deneyin. Sayaç toplamı tek başına doğruluk göstermez. Videodan fazla, eksik ve yanlış tel olaylarını ayrı sayın. Altı telde her tel için tekrarlayın.
- Yatay ve dikeyde aynı perdeye dokunun. Yakınlığı ve dönüşü değiştirin. Elleri kadraj dışına çıkarıp geri getirin. Kendiliğinden ses çıkmamalı.
- Analiz/sn çıkarım hızıdır. İşlem ms kameradan gelen görüntünün işlenme süresidir. xRun ses akışında taşma veya yetersiz veri olaylarını, kayıp sayıları olay ve kayıt kuyruğunda düşenleri gösterir. Bunlar hareketten hoparlöre geçen süre değildir.
- Harici yüksek hızlı kamera ile el ve ekranı, aynı zaman tabanında mikrofonla hoparlörü kaydedin. Parmağın referans çizgiyi geçtiği an ile ses başlangıcını en az 100 kez karşılaştırın. Ortanca, yüzde 95 ve en yüksek değeri bildirin. Kayıt açık ve kapalıyken ayrı ölçün.
- 10 dakikalık MP4'ün ilk ve son vuruşunda duyulan ses ile görsel vuruş arasındaki farkı karşılaştırın. Bluetooth'u ayrıca deneyin.

[Elektro gitarı sıfırdan öğren](GITAR.md) · [Android ses rehberi](https://developer.android.com/games/sdk/oboe/low-latency-audio) · [El modeli](https://ai.google.dev/edge/mediapipe/solutions/vision/hand_landmarker/android) · [Oboe](https://github.com/google/oboe)
