# PrintMašina

<img src="packaging/printmasina.png" alt="PrintMašina app icon" width="72" align="right">

**Batch-print PDFs on Windows and Linux.** PrintMašina lets you select multiple PDFs in File Explorer, review them in one queue, and send the batch to a printer without opening each file in Adobe Acrobat.

Created by [Linux-Alex](https://github.com/Linux-Alex).

[![Latest release](https://img.shields.io/github/v/release/Linux-Alex/Print-Masina?label=release)](https://github.com/Linux-Alex/Print-Masina/releases/latest)
[![GNU GPLv3 license](https://img.shields.io/github/license/Linux-Alex/Print-Masina)](LICENSE)
[![Translation status](https://hosted.weblate.org/widget/print-masina/svg-badge.svg)](https://hosted.weblate.org/engage/print-masina/)

![PrintMašina with four PDFs in the print queue](assets/print-queue.png)

## Download

| Platform | Package |
| --- | --- |
| Windows x64 | [Portable ZIP](https://github.com/Linux-Alex/Print-Masina/releases/download/v1.1.0/PrintMasina-1.1.0-windows-x64.zip) |
| Ubuntu 26.04 x86-64 | [DEB package](https://github.com/Linux-Alex/Print-Masina/releases/download/v1.1.0/printmasina_1.1.0_amd64.deb) |
| Other Linux distributions | [Build from source](#build-from-source) |

## Print a batch

### Windows

1. Extract the ZIP to a folder you intend to keep and run **PrintMasina.exe**.
2. Choose **Integration → Enable file manager integration**.
3. In File Explorer, select the PDFs, right-click, and choose **Print with PrintMašina**. On Windows 11, first choose **Show more options**.
4. Review the queue, choose a printer, then confirm **Print**.

Use **Integration → Disable file manager integration** before deleting the portable app. If you move the app, enable integration again from its new folder.

### Linux

Install the DEB with `sudo apt install ./printmasina_1.1.0_amd64.deb`. Open the app and drop PDFs into the queue, select **Open With → PrintMašina** in your file manager, or pass paths from a terminal.

~~~sh
PrintMasina "Dispatch labels.pdf" "Packing slips.pdf"
~~~

The DEB installs the application launcher. If you run a build directly, **Integration → Enable file manager integration** adds a launcher for your account.

### Queue and printer options

- Drag PDFs in the queue to set their print order.
- Set color or grayscale, one- or two-sided printing, paper size, orientation, and copies. Available options depend on the printer driver.
- Turn on **Show preview before printing** in **Advanced settings** to browse the queued documents.
- Choose **PDF file** as the destination to save the batch as one PDF.

<details>
<summary>Preview screenshot</summary>

![PrintMašina preview showing one PDF from the batch](assets/batch-preview.png)
</details>

## Languages and translations

| Language | Availability |
| --- | --- |
| English | Source language, included in v1.1.0 |
| Slovenščina (Slovenian) | Included in v1.1.0 |
| Deutsch (German) | Included in v1.1.0 |
| Italiano (Italian) | Available in source builds for the next release |
| Magyar (Hungarian) | Available in source builds for the next release |
| Español (Spanish) | Available in source builds for the next release |
| Français (French) | Available in source builds for the next release |
| Suomi (Finnish) | Available in source builds for the next release |
| Svenska (Swedish) | Available in source builds for the next release |
| 简体中文 (Simplified Chinese) | Available in source builds for the next release |

The current source build lets you switch languages in **View → Language**, or follow your system settings. For a one-time override, close PrintMašina and start it with a flag such as `--language sl`, `--language it`, or `--language zh-CN`. Regional codes such as `de-AT` and `de_AT` also work.

More languages are welcome. [Help translate PrintMašina on Weblate](https://hosted.weblate.org/engage/print-masina/). Translation contributions are licensed under GPL-3.0.

<details>
<summary>Weblate configuration</summary>

The desktop component uses the Qt Linguist catalogs in [i18n](i18n). CMake automatically bundles new `PrintMasina_*.ts` files.

| Setting | Value |
| --- | --- |
| File format | Qt Linguist translation file (version 2) |
| File mask | `i18n/PrintMasina_*.ts` |
| Source language | English |
| Monolingual base language file | Leave empty |
| Template for new translations | `i18n/PrintMasina_de.ts` |

Changes flow back to GitHub through Weblate pull requests. [Qt Linguist format documentation](https://docs.weblate.org/en/latest/formats/qt.html)

</details>

## Build from source

You need a C++17 compiler, CMake, and Qt 6.4 or newer with Widgets, Print Support, PDF, PDF Widgets, Network, and Linguist Tools. For Windows, use a compiler that matches your Qt kit.

~~~sh
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --config Release
~~~

On Linux, build a DEB with `cpack --config build-release/CPackConfig.cmake -G DEB`. On Windows, run your Qt kit’s `windeployqt --release` on the executable to collect its runtime dependencies.

## License

PrintMašina is distributed under the [GNU General Public License v3](LICENSE). The app icon is original artwork, and the screenshots show the running app with sample PDFs.
