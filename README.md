# Dağıtık Sistemlerde Softmax Tabanlı Yük Dengeleyici

Bu proje, bir küme (cluster) içerisindeki sunuculara gelen istekleri akıllı bir şekilde dağıtan, C dili ile yazılmış bir istemci taraflı yük dengeleyici (load balancer) simülasyonudur. Sistem, klasik algoritmaların aksine çevreye uyum sağlayan otonom bir ajan (agent) gibi çalışır.

## 1. Sistemin Mantığı: "Sense-Think-Act" Döngüsü

Sıradan yük dengeleyiciler (Round-Robin vb.) sunucu durumunu kontrol etmeden körü körüne dağıtım yapar. Bizim tasarladığımız çözüm ise şu döngüyü takip eder:

* **Act (Seçim):** Mevcut performans verilerine dayanarak olasılıksal bir seçim yapar.
* **Sense (Algılama):** Seçilen sunucunun yanıt süresini ölçer.
* **Think (Öğrenme):** Alınan yanıt süresine göre sunucunun "kalite puanını" günceller.
* **Reflect (Öz-Değerlendirme):** Sistem genelinde bir yavaşlama varsa, keşif (exploration) oranını artırmak için kendi parametrelerini kalibre eder.

## 2. Kullanılan Algoritma ve Nedenleri

### Softmax Action Selection
Klasik "En iyi olanı seç" mantığı yerine Softmax kullanılmıştır. Bu fonksiyon, sunucu puanlarını 0 ile 1 arasında değişen olasılık değerlerine dönüştürür.

Formül: P(i) = exp(Q_i / tau) / SUM(exp(Q_j / tau))

* **Neden Softmax?** En iyi sunucuya öncelik verirken, diğer sunucuları tamamen sistem dışı bırakmaz. Bu, yavaş bir sunucunun düzelip düzelmediğini anlamak için "keşif" (exploration) imkanı sağlar.

### Nümerik Stabilite (Numerical Stability)
Eksponansiyel hesaplamalar içeren Softmax, yüksek puanlarda işlemci seviyesinde taşma (overflow) hatasına neden olabilir. 
* **Çözüm:** Kod içerisinde her puan değerinden, mevcut en yüksek puanın çıkarılması işlemi (Max-Subtraction) uygulanmıştır. Bu matematiksel yöntem, sonucun doğruluğunu bozmadan hesaplamayı güvenli aralıkta tutar.

### Durağan Olmayan (Non-Stationary) Dağıtım
Sunucu performansları zamanla değiştiği için sabit bir öğrenme katsayısı (alpha) kullanılmıştır. Bu, ajanın çok eski verileri unutmasını ve her zaman en güncel performansa odaklanmasını sağlar.

## 3. Çalışma Zamanı Analizi (Complexity)

| İşlem | Karmaşıklık | Açıklama |
| :--- | :--- | :--- |
| **Sunucu Seçimi** | O(K) | K adet sunucu için olasılıkların tek tek taranması. |
| **Puan Güncelleme** | O(1) | Sadece seçilen sunucunun verisi güncellenir. |
| **Hafıza Yönetimi** | O(1) | Ring Buffer (Dairesel Kuyruk) sayesinde sabit zamanda kayıt yapılır. |

## 4. Dosya İçeriği ve Derleme

* **load_balancer.c:** Sistemin mantığını, veri yapılarını ve simülasyon döngüsünü içeren ana kaynak kodu.

### Derleme Komutu:
Matematiksel fonksiyonlar (exp, pow) kullanıldığı için derleme sırasında -lm bayrağı eklenmelidir:

```bash
gcc load_balancer.c -o load_balancer -lm
