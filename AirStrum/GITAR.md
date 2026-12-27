# Elektro gitarı tek telden öğren

## 1. Teli çekince ne olur?

Teli yana çektiğinde gerilim onu eski yerine geri götürür. Telin kütlesi yüzünden denge noktasını aşar ve ters yöne hareket eder. Bu hareket tekrarlandıkça tel titreşir. Titreşim gitgide sönümlenir. Saniyedeki tekrar sayısı frekanstır ve hertz (Hz) ile ölçülür. 110 Hz, saniyede 110 çevrim demektir. Genlik ne kadar büyükse aynı sistemde sinyal genellikle o kadar güçlüdür.

İdeal, iki ucu sabit bir telin temel frekansı

```
f = (1 / 2L) × √(T / μ)
```

L titreşebilen uzunluk (metre), T gerilim (newton), μ birim uzunluğun kütlesidir (kg/m). Diğerleri sabitken tel kısalırsa ses tizleşir. Gerilim artarsa da tizleşir. Birim uzunluğun kütlesi artınca ses kalınlaşır. Gerçek gitarda akort burgusu gerilimi ayarlar. AirStrum'da nota ayarı hedef frekansı doğrudan belirler. Kalınlık kontrolü sesin başlangıç parlaklığını ve telin görünümünü etkiler.

## 2. Baş, sap ve gövde

- **Başlık ve burgular** telleri tutar. Burgu çevrildikçe tel sarılır veya gevşer.
- **Üst eşik** açık telin sap tarafındaki başlangıcıdır. Tellerin aralığını ve yüksekliğini belirlemeye yardım eder.
- **Sap ve klavye** parmakların yerleştiği bölümdür. Gerçek sapın içindeki ayar çubuğu tel çekişinin yarattığı eğriliği dengelemeye yarar.
- **Perde demirleri** titreşim uzunluğunu hassas biçimde sınırlar. Parmağını iki demir arasına, gövde tarafındaki demirin hemen gerisine koyarsın. Gerçekte sesi belirleyen temas o demirde olur.
- **Köprü ve köprü eşikleri** telin gövde tarafını tutar. Gerçek gitarda her telin ince uzunluk ayarı üst perdelerde de doğru akort vermesine yardımcı olur. Buna entonasyon ayarı denir.
- **Gövde** köprü, manyetikler, kontrol devresi ve sap için mekanik destek sağlar. Katı gövdeli elektro gitar akustik gitarın geniş rezonans kutusuna ihtiyaç duymaz.
- **Manyetik, seçici, ses ve ton düğmeleri** titreşimin elektrik çıkışına nasıl taşınacağını belirler. Fiziksel gitarda çıkış jakı kablo ile amfiye bağlanır. Ekrandaki düğmeler model ayrıntısıdır. Dijital kontroller Kur menüsündedir.

## 3. Notalar ve perdeler

Standart akort aşağıdaki gibidir. Uygulamada ekranın üstündeki tel, klasik gitar numaralandırmasında 6. teldir.

| Ekran | Gitar | Nota | MIDI | Hz |
|---|---|---|---|---|
| 1 | 6 | Mi E2 | 40 | 82,41 |
| 2 | 5 | La A2 | 45 | 110,00 |
| 3 | 4 | Re D3 | 50 | 146,83 |
| 4 | 3 | Sol G3 | 55 | 196,00 |
| 5 | 2 | Si B3 | 59 | 246,94 |
| 6 | 1 | Mi E4 | 64 | 329,63 |

Açık tel, sapta hiçbir perdeye basmadan duyduğun sestir. Bir perde bir yarım sestir. Batı müziğindeki eşit aralıklı düzende 12 yarım ses bir oktavdır. Her yarım seste frekans 2'nin 1/12 kuvveti kadar katlanır. Aynı nota bir üst oktavda iki kat frekanstadır.

```
frekans = 440 × 2^((açık MIDI + perde − 69) / 12)
eşikten uzaklık = tel boyu × (1 − 2^(−perde / 12))
```

Örneğin La teli 110 Hz'dir. 12. perdede titreşen kısmın uzunluğu yarıya iner ve 220 Hz duyulur. 648 mm ölçülü bir gitarda 1. perde üst eşikten yaklaşık 36,37 mm, 12. perde 324 mm uzaktadır. Sonraki perdeler giderek sıklaşır. Bu yüzden eşit genişlikte çizilmiş perde kutuları gerçek gitar konumlarını vermez.

## 4. Neden aynı notayı çalan iki gitar farklı duyulur?

Bir tel tek bir frekansta hareket etmez. Temel sesin yanında yaklaşık 2, 3, 4 kat frekanslarda titreşim bileşenleri vardır. Bunlara harmonikler denir. Penanın konumu, sertliği, telin kalınlığı ve manyetiğin yeri hangi harmoniklerin belirgin olacağını değiştirir. Köprüye yakın vuruş çoğu zaman daha parlak, ortaya yakın vuruş daha yuvarlak duyulur.

Metal tel manyetiğin alanında titreştiğinde bobinden geçen manyetik akı değişir. Bu değişim bobinde küçük bir gerilim üretir. Tek bobinli manyetikler (single-coil) çoğunlukla parlaktır. Çift bobinli humbucker'da sarım ve mıknatıs yönleri uygun seçilerek dışarıdan gelen ortak uğultu azaltılırken telin sinyali korunur. Ses karakteri bobin, yük, kablo ve devreye de bağlıdır. Uygulamada iki karakter farklı okuma noktası ve filtrele modellenir.

## 5. Sinyalin amfiden hoparlöre yolculuğu

1. Giriş ve ön yükselteç küçük sinyali güçlendirir. Gain yükseldikçe sonraki kat daha güçlü sürülür.
2. Overdrive sinyalin tepesini kademeli ezer. Distortion daha sert sınırlar. Bu doğrusal olmayan işlemler yeni harmonikler oluşturur.
3. Bas, orta ve tiz ayarları frekans bölgelerinin dengesini değiştirir. Fazla bas, aynı anda birkaç tel çalarken ayrıntıyı örtebilir.
4. Güç katı, hoparlör ve kabin fiziksel sistemde son sesi biçimlendirir. Hoparlörün her frekansa tepkisi aynı değildir. IR, çok kısa bir darbeye sistemin verdiği yanıttır. Sayısal sesin bu yanıtla evrişimi kabin rengini taklit edebilir.
5. Reverb bir odadaki çok sayıda yansımayı, delay ise ayrık tekrarları taklit eder. Performans gecikmesi ölçerken ikisini de kapat.

AirStrum ses motorunda pena kısa bir gürültü ve üçgensel başlangıç şekli oluşturur. Karplus–Strong döngüsünde örnekler bir tampon içinde dolaşır. Her turda komşu örnekler ortalanır ve bir miktar enerji kaybolur. 48.000 Hz örnekleme hızında 110 Hz için yaklaşık 436,36 örneklik dönem gerekir. Tam sayı olmayan kısım doğrusal enterpolasyonla okunur. Ortalama filtresinin yaklaşık yarım örneklik gecikmesi hesaba katılır. Kabin 64 katsayılı sentetik darbe yanıtı kullanır. Oda etkisi üç geri beslemeli gecikmeyle oluşturulur. Bu seçimler gerçek bir amfinin ölçülmüş modeliyle aynı doğruluğu garanti etmez.

## 6. İki el birlikte nasıl çalar?

- **Pena** teli çekip bırakır. Sağ elde uçları birleştirip teli dik kes. Yavaş ve hızlı hareketlerin sesini karşılaştır.
- **Akor** aynı anda duyulan birkaç notadır. Birden fazla telde farklı perdeler seçebilirsin. Farklı tellerde aynı notayı elde etmek de mümkündür. Kalın Mi telinde 5. perde ile açık La aynı temel frekansı verir.
- **Bend** fiziksel telin yana çekilerek gerilmesidir. Uygulama aynı perde bölgesindeki enine hareketi perde yüksekliğine dönüştürür.
- **Vibrato** bir notanın perdesini az miktarda ileri geri değiştirir. Parmak ucunu telin üstünde küçük hareketlerle gezdir.
- **Palm mute** sağ avucun köprüye yakın yerde telleri hafifçe sönümlemesidir. Uygulamada köprüye çok yakın vuruş veya menüdeki susturma ayarı bu davranışı taklit eder.
- **Sustain** notanın sönmeden ne kadar devam ettiğidir. Fiziksel gitarda mekanik kayıplar, tel, çalım ve yükseltici etkili olur.

İlk alıştırma için yalnızca bir tel aç. Bir kez vur ve sönmesini dinle. Aynı telde 12. perdeyi dene. Sonra iki tel açarak birine dokunmadan diğerini çalmaya çalış. Bu sırada telin üstünden geçip geri dönmek iki ayrı vuruş sayılır. Tek vuruş istiyorsan dönüşte penayı aç.
