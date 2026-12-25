# PrintMašina

<img src="packaging/printmasina.png" alt="PrintMašina app icon" width="72" align="right">

PrintMašina is a Windows and Linux desktop app for batch-printing PDFs. It started as a way to print a whole selection from Windows File Explorer without opening every document in Adobe Acrobat. Select the files, review their order in one queue, and send the batch to your printer.

![PrintMašina with four PDFs in the print queue](assets/print-queue.png)

## Windows

1. Extract the Windows x64 release ZIP to a folder you intend to keep and run **PrintMasina.exe**.
2. In PrintMašina, choose **Integration → Enable file manager integration**. This registers the command for your Windows account.
3. In File Explorer, select the PDFs, right-click, and choose **Print with PrintMašina**. On Windows 11, first choose **Show more options**.
4. Review the queue, choose a printer, and click **Print**. Confirm the batch in the print dialog.

Before deleting the portable app, use **Integration → Disable file manager integration** to remove its Explorer command. If you move the app, enable integration again from the new location.

## Linux

Install the release DEB on Ubuntu 26.04 x86-64, or build against your distribution's Qt packages.

~~~sh
sudo apt install ./printmasina_1.1.0_amd64.deb
~~~

Open PrintMašina from your application menu. Drop PDFs into the queue, use your file manager's **Open With** menu, or pass paths from a terminal.

~~~sh
PrintMasina "Dispatch labels.pdf" "Packing slips.pdf"
~~~

The DEB installs the application launcher. When running a build directly, **Integration → Enable file manager integration** adds a launcher for your account.

## Print options

- Drag PDFs in the queue to change their print order.
- Choose color or grayscale, single-sided or double-sided printing, paper size, orientation, and copies. Available printer options depend on the driver.
- Turn on **Show preview before printing** in **Advanced settings** to browse the queued documents before submitting a batch.
- Choose **PDF file** as the destination to save the batch as one PDF.

<details>
<summary>Preview screenshot</summary>

![PrintMašina preview showing one PDF from the batch](assets/batch-preview.png)
</details>

## Build from source

You need a C++17 compiler, CMake, and Qt 6.4 or newer with Widgets, Print Support, PDF, PDF Widgets, Network, and Linguist Tools. For Windows, use a compiler that matches your Qt kit.

~~~sh
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --config Release
~~~

On Linux, build the DEB with `cpack --config build-release/CPackConfig.cmake -G DEB`. On Windows, run your Qt kit's `windeployqt --release` on the built executable before zipping the executable and deployed DLLs together.

## Languages

English is the source language. Choose **View → Language** to switch translations immediately and save your preference. **System language** follows your system preferences. To override the language for one launch, close PrintMašina first and run it with `--language CODE`. Locale tags such as `de-AT` and `de_AT` are supported.

## Translations

Help translate PrintMašina into your language using Weblate.

[![Translation status](https://hosted.weblate.org/widget/print-masina/svg-badge.svg)](https://hosted.weblate.org/engage/print-masina/)

Translation contributions are welcome and licensed under GPL-3.0.

You can find additional badges under [Weblate status widgets](https://hosted.weblate.org/widgets/print-masina/).

The Weblate desktop component uses the Qt Linguist catalogs in [i18n](i18n). The build automatically bundles new `PrintMasina_*.ts` catalogs from that directory.

| Setting | Value |
| --- | --- |
| File format | Qt Linguist translation file (version 2) |
| File mask | `i18n/PrintMasina_*.ts` |
| Source language | English |
| Monolingual base language file | Leave empty |
| Template for new translations | `i18n/PrintMasina_de.ts` |

Weblate can send translation changes back through the GitHub integration. [Weblate Qt Linguist setup](https://docs.weblate.org/en/latest/formats/qt.html)

## License

PrintMašina is distributed under the [GNU General Public License v3](LICENSE). The app icon is original artwork created for this project. The screenshots were captured from the running app with sample PDFs.
