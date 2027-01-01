# Źródła instrukcji PDF / PDF manual sources

`instrukcja_pl.md` i `manual_en.md` – treść instrukcji. W miejsca `{{AUTONAPRAWA}}`, `{{LOGI}}`, `{{PLYTKI}}` wstawiana jest treść `docs/AUTONAPRAWA.md` / `AUTO_REPAIR.md`, `docs/LOGI_MQTT_UDP.md` / `LOGS_MQTT_UDP.md` i `PLYTKI.md` / `BOARDS.md` (nagłówki o poziom niżej). PDF: pandoc → HTML ze `styl.css` → Chrome „Drukuj do PDF” (A4).

The placeholders are replaced with the contents of the listed documents (headings one level down). PDF: pandoc → HTML with `styl.css` → Chrome "Print to PDF" (A4).
