#include "windowsshell.h"

#include <QMetaObject>
#include <QPointer>
#include <objbase.h>
#include <shlobj.h>
#include <string>

namespace
{
constexpr CLSID printClassId =
    {0x90fd53ce, 0x481e, 0x49b0, {0x95, 0xd7, 0xa2, 0x9c, 0x36, 0x2b, 0x01, 0x6e}};

class PdfDropTarget final : public IDropTarget
{
public:
    explicit PdfDropTarget(WindowsShell *shell) : shell(shell) {}

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **object) override
    {
        *object = nullptr;
        if (id != IID_IUnknown && id != IID_IDropTarget) {
            return E_NOINTERFACE;
        }
        *object = static_cast<IDropTarget *>(this);
        AddRef();
        return S_OK;
    }

    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override
    {
        const ULONG remaining = --refs;
        if (remaining == 0) {
            delete this;
        }
        return remaining;
    }

    HRESULT STDMETHODCALLTYPE DragEnter(IDataObject *, DWORD, POINTL, DWORD *effect) override
    {
        *effect &= DROPEFFECT_COPY;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE DragOver(DWORD, POINTL, DWORD *effect) override
    {
        *effect &= DROPEFFECT_COPY;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE DragLeave() override { return S_OK; }

    HRESULT STDMETHODCALLTYPE Drop(IDataObject *data, DWORD, POINTL, DWORD *effect) override
    {
        *effect = DROPEFFECT_NONE;
        if (!data || !shell) {
            return E_INVALIDARG;
        }

        QStringList paths;
        FORMATETC format{CF_HDROP, nullptr, DVASPECT_CONTENT, -1, TYMED_HGLOBAL};
        STGMEDIUM medium{};
        if (SUCCEEDED(data->GetData(&format, &medium))) {
            const auto drop = reinterpret_cast<HDROP>(medium.hGlobal);
            const UINT count = DragQueryFileW(drop, 0xffffffff, nullptr, 0);
            for (UINT i = 0; i < count; ++i) {
                const UINT length = DragQueryFileW(drop, i, nullptr, 0);
                std::wstring path(length + 1, L'\0');
                if (DragQueryFileW(drop, i, path.data(), length + 1) != 0) {
                    paths.append(QString::fromWCharArray(path.data(), length));
                }
            }
            ReleaseStgMedium(&medium);
        }

        if (paths.isEmpty()) {
            IShellItemArray *items = nullptr;
            const HRESULT result = SHCreateShellItemArrayFromDataObject(data, IID_PPV_ARGS(&items));
            if (FAILED(result)) {
                return result;
            }

            DWORD count = 0;
            items->GetCount(&count);
            for (DWORD i = 0; i < count; ++i) {
                IShellItem *item = nullptr;
                if (SUCCEEDED(items->GetItemAt(i, &item))) {
                    PWSTR path = nullptr;
                    if (SUCCEEDED(item->GetDisplayName(SIGDN_FILESYSPATH, &path))) {
                        paths.append(QString::fromWCharArray(path));
                        CoTaskMemFree(path);
                    }
                    item->Release();
                }
            }
            items->Release();
        }
        if (paths.isEmpty()) {
            return S_FALSE;
        }

        // Let Explorer return before showing or changing any application windows.
        QMetaObject::invokeMethod(shell, [shell = shell, paths]() {
            if (shell) {
                emit shell->filesSelected(paths);
            }
        }, Qt::QueuedConnection);
        *effect = DROPEFFECT_COPY;
        return S_OK;
    }

private:
    ULONG refs = 1;
    QPointer<WindowsShell> shell;
};

class PdfDropFactory final : public IClassFactory
{
public:
    explicit PdfDropFactory(WindowsShell *shell) : shell(shell) {}

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID id, void **object) override
    {
        *object = nullptr;
        if (id != IID_IUnknown && id != IID_IClassFactory) {
            return E_NOINTERFACE;
        }
        *object = static_cast<IClassFactory *>(this);
        AddRef();
        return S_OK;
    }

    ULONG STDMETHODCALLTYPE AddRef() override { return ++refs; }
    ULONG STDMETHODCALLTYPE Release() override
    {
        const ULONG remaining = --refs;
        if (remaining == 0) {
            delete this;
        }
        return remaining;
    }

    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown *outer, REFIID id, void **object) override
    {
        *object = nullptr;
        if (outer) {
            return CLASS_E_NOAGGREGATION;
        }

        auto *target = new PdfDropTarget(shell);
        const HRESULT result = target->QueryInterface(id, object);
        target->Release();
        return result;
    }

    HRESULT STDMETHODCALLTYPE LockServer(BOOL) override { return S_OK; }

private:
    ULONG refs = 1;
    WindowsShell *shell;
};
}

WindowsShell::WindowsShell(QObject *parent)
    : QObject(parent)
{
    initialized = SUCCEEDED(CoInitializeEx(nullptr, COINIT_APARTMENTTHREADED));
    if (initialized) {
        auto *factory = new PdfDropFactory(this);
        CoRegisterClassObject(printClassId, factory, CLSCTX_LOCAL_SERVER, REGCLS_MULTIPLEUSE, &registration);
        factory->Release();
    }
}

WindowsShell::~WindowsShell()
{
    if (registration != 0) {
        CoRevokeClassObject(registration);
    }
    if (initialized) {
        CoUninitialize();
    }
}

QString WindowsShell::classId()
{
    wchar_t text[39] = {};
    StringFromGUID2(printClassId, text, int(sizeof(text) / sizeof(*text)));
    return QString::fromWCharArray(text);
}
