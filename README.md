# RetroPhone MP3 – Embedded Audio Controller

## Opis Projektu
System wbudowany przekształcający analogowy telefon z tarczą numerową w cyfrowy odtwarzacz audio. Projekt integruje mechaniczną tarczę impulsową z mikrokontrolerem **ESP32S3** oraz modułem **DFPlayer Mini**, umożliwiając dostęp do biblioteki do 999 utworów poprzez dekodowanie sygnałów standardu NSA/NSR.

## Kluczowe Rozwiązania Techniczne

### 1. Dekodowanie Interfejsu Impulsowego
Zaimplementowano maszynę stanów do analizy sygnałów z tarczy mechanicznej:
* **NSA (Styk skracający):** Monitorowanie stanu aktywności tarczy.
* **NSR (Impulsator):** Zliczanie przerw w obwodzie odpowiadających wybranej cyfrze.
* **Software Debouncing:** Zastosowanie filtrów czasowych oraz okresu karencji, eliminujących drgania styków i zakłócenia mechaniczne podczas powrotu tarczy.

### 2. Logika Sterowania i UX
Zastosowano różnicowanie czasowe sygnałów dla przełącznika słuchawki:
* **Short Press (<1s):** Funkcja zatwierdzenia numeru dla wartości 1-2 cyfrowych lub przejście do następnego utworu.
* **Long Press (>1s):** Wznowienie odtwarzania.
* **Auto-Play:** Automatyczne wyzwalanie odtwarzania po wprowadzeniu 3 cyfr.

### 3. Zarządzanie Zasobami Audio
* **Dynamiczne Skanowanie:** Wykorzystanie funkcji `readFileCounts` do automatycznej inicjalizacji rozmiaru biblioteki przy starcie systemu.
* **Algorytm Shuffle:** Implementacja losowania bez powtórek oparta na bitowej tablicy stanów, optymalizująca zużycie pamięci RAM przy dużej liczbie rekordów.

## Specyfikacja Hardware

| Komponent | Pin ESP32S3 | Funkcja |
|:---|:---|:---|
| **DF_RX / DF_TX** | D7 / D6 | Komunikacja UART (9600 bps) |
| **SENSOR_PIN** | D1 | Przełącznik słuchawki (NC) |
| **BUSY_PIN** | D4 | Monitorowanie stanu pracy inwertera |
| **DIAL_NSR** | D2 | Wejście impulsowe tarczy |
| **DIAL_NSA** | D3 | Wejście stanu pracy tarczy |

## Struktura Danych (Karta SD)
Wymagany format systemu plików: **FAT32**. Pliki muszą znajdować się w katalogu `/MP3` i posiadać 4-cyfrowy prefiks indeksujący.

```text
SD_ROOT
└── MP3
    ├── 0001.mp3
    ├── 0002.mp3
    └── [0003-0999].mp3
```
## Prezentacja działania

<div align="center">

  <img src="fig/retrophonemp.jpeg" width="900" alt="Wnętrze telefonu">
  <p><i>Widok na wewnętrzne komponenty zmodyfikowanego telefonu.</i></p>

  <br> <a href="https://youtube.com/shorts/fwTMvOgNWII">
    <img src="https://img.youtube.com/vi/fwTMvOgNWII/maxresdefault.jpg" width="900" alt="Demonstracja działania">
  </a>
  <p><b>Kliknij powyżej, aby zobaczyć krótką demonstrację wideo na YouTube Shorts.</b></p>

</div>


