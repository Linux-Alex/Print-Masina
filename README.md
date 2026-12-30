
# PrintMašina

<img src="packaging/printmasina.png" alt="PrintMašina app icon" width="72" align="right">

**Batch-print PDFs on Windows and Linux.**

PrintMašina lets you select multiple PDFs in your file manager, review them in a single queue, and send the entire batch to a printer without opening each file individually in Adobe Acrobat.

Created by [Linux-Alex](https://github.com/Linux-Alex).

[![Latest release](https://img.shields.io/github/v/release/Linux-Alex/Print-Masina?label=release)](https://github.com/Linux-Alex/Print-Masina/releases/latest)
[![GNU GPLv3 license](https://img.shields.io/github/license/Linux-Alex/Print-Masina)](LICENSE)
[![Translation status](https://hosted.weblate.org/widget/print-masina/svg-badge.svg)](https://hosted.weblate.org/engage/print-masina/)
[![GitHub stars](https://img.shields.io/github/stars/Linux-Alex/Print-Masina)](https://github.com/Linux-Alex/Print-Masina/stargazers)
[![GitHub downloads](https://img.shields.io/github/downloads/Linux-Alex/Print-Masina/total)](https://github.com/Linux-Alex/Print-Masina/releases)

![PrintMašina with four PDFs in the print queue](assets/print-queue.png)

## Features

- Batch-print multiple PDF documents from a single window.
- Windows and Linux support.
- File manager integration.
- Drag-and-drop PDF files into the print queue.
- Reorder documents before printing.
- Configurable printer and paper settings.
- Color and grayscale printing.
- Single-sided and double-sided printing.
- PDF preview before printing.
- Combine multiple documents into a single PDF.
- Multilingual interface with community-driven translations.
- Free and open-source software.

## Why PrintMašina?

PrintMašina was originally developed to solve a real workplace problem.

Our employees relied on Adobe Acrobat Reader to batch-print PDF documents directly from Windows File Explorer. However, recurring software issues caused computers to freeze, making this otherwise useful workflow unreliable.

After removing Adobe Acrobat Reader from the affected computers, employees lost an important feature they depended on every day.

PrintMašina was created to restore that functionality through a lightweight, dedicated application that allows users to manage and print multiple PDF documents from a single window.

Originally developed as an internal project, PrintMašina is now publicly available as free and open-source software for both Windows and Linux.

## Download

| Platform | Package |
| --- | --- |
| Windows x64 | [Portable ZIP](https://github.com/Linux-Alex/Print-Masina/releases/download/v1.1.1/PrintMasina-1.1.1-windows-x64.zip) |
| Ubuntu 26.04 x86-64 | [DEB package](https://github.com/Linux-Alex/Print-Masina/releases/download/v1.1.1/printmasina_1.1.1_amd64.deb) |
| Other Linux distributions | [Build from source](#build-from-source) |

Visit the [GitHub Releases](https://github.com/Linux-Alex/Print-Masina/releases/latest) page for the latest available version.

## Print a batch

### Windows

1. Extract the ZIP archive to a folder you intend to keep.
2. Run **PrintMasina.exe**.
3. Choose **Integration → Enable file manager integration**.
4. In File Explorer, select the PDF documents you want to print.
5. Right-click and choose **Print with PrintMašina**. On Windows 11, first choose **Show more options**.
6. Review the print queue, select your printer, and confirm **Print**.

> Use **Integration → Disable file manager integration** before deleting the portable application. If you move the application, enable integration again from its new location.

### Linux

Install the DEB package:

~~~sh
sudo apt install ./printmasina_1.1.1_amd64.deb
~~~

You can add PDF documents to PrintMašina in several ways:

- Open the application and drag PDF files into the queue.
- Select PDF files in your file manager and choose **Open With → PrintMašina**.
- Pass PDF file paths directly from a terminal.

~~~sh
PrintMasina "Dispatch labels.pdf" "Packing slips.pdf"
~~~

The DEB package automatically installs the application launcher.

If you run a build directly, choose **Integration → Enable file manager integration** to add a launcher for your user account.

### Queue and printer options

- Drag PDF documents within the queue to change their print order.
- Configure color or grayscale printing.
- Choose single-sided or double-sided printing.
- Configure paper size, orientation, and the number of copies.
- Enable **Show preview before printing** in **Advanced settings** to browse the queued documents.
- Choose **PDF file** as the destination to save the entire batch as a single PDF document.

Available printing options depend on your printer and its driver.

<details>
<summary>Preview screenshot</summary>

![PrintMašina preview showing one PDF from the batch](assets/batch-preview.png)

</details>

## Languages and translations

PrintMašina is designed to be accessible to users worldwide.

Translations are community-driven and managed through [Weblate](https://hosted.weblate.org/projects/print-masina/desktop/), an open-source collaborative translation platform.

### Available languages

| Language | Native name | Locale code |
| --- | --- | --- |
| Chinese (Simplified) | 简体中文 | `zh-Hans` |
| English | English | `en` (source language) |
| Estonian | Eesti | `et` |
| Finnish | Suomi | `fi` |
| French | Français | `fr` |
| German | Deutsch | `de` |
| Hungarian | Magyar | `hu` |
| Italian | Italiano | `it` |
| Slovenian | Slovenščina | `sl` |
| Spanish | Español | `es` |
| Swedish | Svenska | `sv` |

Choose **View → Language** to switch languages immediately or follow your system language settings.

For a one-time language override, close PrintMašina and start it with a language flag:

~~~sh
PrintMasina --language sl
~~~

Other examples include `--language it`, `--language de`, and `--language zh-CN`.

Regional locale codes such as `de-AT` and `de_AT` are also supported.

> New translations and translation improvements may become available on Weblate before they are included in an official release.

### Translation progress

The following overview reflects the current translation progress on Weblate.

[![Translation progress](https://hosted.weblate.org/widget/print-masina/desktop/multi-auto.svg)](https://hosted.weblate.org/engage/print-masina/)

### Help translate PrintMašina

Do you speak a language that is not yet supported, or have you noticed a translation that could be improved?

Everyone is welcome to contribute. No programming experience is required!

1. Visit [PrintMašina on Weblate](https://hosted.weblate.org/engage/print-masina/) and sign in.
2. Select your language in the **Desktop application** component.
3. If your language is missing, choose **Start new translation**.
4. Translate, review, or improve existing strings.
5. Keep placeholders such as `%1` and `%2` intact.
6. Preserve the application name **PrintMašina**.

Translation contributions are licensed under GPL-3.0.

[![Help translate PrintMašina](https://hosted.weblate.org/widget/print-masina/desktop/287x66-white.png)](https://hosted.weblate.org/engage/print-masina/)

### Translation contributors

PrintMašina would not be as accessible without the people who generously contribute their time, knowledge, and language skills.

A special thank you to our community translators:

| Contributor | Contribution |
| --- | --- |
| **Priit Jõerüüt** | Translation contributions |

Every translation, correction, and review helps make PrintMašina more accessible to users around the world.

Thank you for being part of the project and supporting open-source software!

See the [translation activity on Weblate](https://hosted.weblate.org/projects/print-masina/desktop/) for the latest community contributions.

<details>
<summary>Technical translation configuration</summary>

PrintMašina uses Qt Linguist translation catalogs located in the [i18n](i18n) directory.

CMake automatically bundles new `PrintMasina_*.ts` translation files during the build process.

| Setting | Value |
| --- | --- |
| Translation platform | Hosted Weblate |
| File format | Qt Linguist translation file (version 2) |
| File mask | `i18n/PrintMasina_*.ts` |
| Source language | English |
| Monolingual base language file | Leave empty |
| Template for new translations | `i18n/PrintMasina_de.ts` |
| Contribution license | GPL-3.0 |

Translation changes are synchronized with GitHub through Weblate pull requests.

For more information, see the [Qt Linguist format documentation](https://docs.weblate.org/en/latest/formats/qt.html).

</details>

## Build from source

### Requirements

- C++17-compatible compiler
- CMake
- Qt 6.4 or newer
- Qt Widgets
- Qt Print Support
- Qt PDF
- Qt PDF Widgets
- Qt Network
- Qt Linguist Tools

On Windows, use a compiler that matches your installed Qt kit.

### Clone the repository

~~~sh
git clone https://github.com/Linux-Alex/Print-Masina.git
cd Print-Masina
~~~

### Build

~~~sh
cmake -S . -B build-release -DCMAKE_BUILD_TYPE=Release
cmake --build build-release --config Release
~~~

### Linux packaging

Build a DEB package using CPack:

~~~sh
cpack --config build-release/CPackConfig.cmake -G DEB
~~~

### Windows packaging

Use your Qt kit's `windeployqt` utility to collect the required runtime dependencies:

~~~powershell
windeployqt --release PrintMasina.exe
~~~

The executable and its runtime dependencies can then be distributed together as a portable application.

## Contributing

Contributions of all kinds are welcome.

You can help improve PrintMašina by:

- Reporting bugs.
- Suggesting new features.
- Improving existing functionality.
- Contributing source code.
- Translating the application.
- Improving documentation.
- Testing on different operating systems, desktop environments, and printers.

If you encounter a problem or have an idea for an improvement, please open a [GitHub issue](https://github.com/Linux-Alex/Print-Masina/issues).

Source code contributions can be submitted through [pull requests](https://github.com/Linux-Alex/Print-Masina/pulls).

For translation contributions, please use [Weblate](https://hosted.weblate.org/engage/print-masina/).

## Support the project

If you find PrintMašina useful, consider giving the repository a star on GitHub.

You can also support the project by sharing it with others, reporting issues, contributing translations, or helping improve the application.

Every contribution helps keep the project growing.

## License

PrintMašina is free and open-source software distributed under the [GNU General Public License v3.0](LICENSE).

The application icon is original artwork, and the screenshots show the running application with sample PDF documents.

---

Made with ❤️ in Slovenia.

**PrintMašina — Less clicking, more printing.**
