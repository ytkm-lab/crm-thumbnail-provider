// Export these symbols for COM registration
#pragma comment(linker, "/export:DllCanUnloadNow")
#pragma comment(linker, "/export:DllGetClassObject")
#pragma comment(linker, "/export:DllRegisterServer")
#pragma comment(linker, "/export:DllUnregisterServer")
// CrmThumbNative.cpp - Windows Explorer thumbnail provider for Canon .CRM (Cinema RAW Light) files.
// Implements IThumbnailProvider + IInitializeWithStream, registered under HKCU (no admin).
// CRM thumbnail = embedded JPEG in a THMB box near the head of the ISO BMFF file.
// Verified layout: [4-byte BE box size]["THMB"][16-byte header][JPEG SOI ... EOI]
//   header h[8:12] (BE) == total JPEG length from SOI through EOI (FFD9).
#define _WIN32_DCOM
#include <windows.h>
#include <ole2.h>
#include <objbase.h>
#include <thumbcache.h>
#include <propsys.h>
#include <gdiplus.h>
#include <vector>

#include <string>

#pragma comment(lib, "ole32.lib")
#pragma comment(lib, "gdiplus.lib")
#pragma comment(lib, "shell32.lib")
#pragma comment(lib, "user32.lib")

// {5B6E7D8C-0A1B-4C2D-9E3F-4A5B6C7D8E9F}
static const CLSID CLSID_CrmThumb =
{ 0x5b6e7d8c, 0x0a1b, 0x4c2d, { 0x9e, 0x3f, 0x4a, 0x5b, 0x6c, 0x7d, 0x8e, 0x9f } };

// {e357fccd-a995-4576-b01f-234630154e96}  IThumbnailProvider
static const IID IID_IThumbnailProvider =
{ 0xe357fccd, 0xa995, 0x4576, { 0xb0, 0x1f, 0x23, 0x46, 0x30, 0x15, 0x4e, 0x96 } };

// {b824b49d-22ac-4161-ac8a-9916e8fa3f7f}  IInitializeWithStream
static const IID IID_IInitializeWithStream =
{ 0xb824b49d, 0x22ac, 0x4161, { 0xac, 0x8a, 0x99, 0x16, 0xe8, 0xfa, 0x3f, 0x7f } };

// Find the JPEG SOI that follows the first "THMB" tag in a head buffer.
static int FindSoiAfterThmb(const unsigned char* buf, long len)
{
    for (long i = 0; i + 20 <= len; ++i) {
        if (buf[i] == 'T' && buf[i+1] == 'H' && buf[i+2] == 'M' && buf[i+3] == 'B') {
            long soi = i + 4 + 16; // tag(4) + header(16)
            if (soi + 2 <= len && buf[soi] == 0xFF && buf[soi+1] == 0xD8) return (int)soi;
        }
    }
    return -1;
}

// h = 16-byte header right before SOI. h[8:12] BE == total JPEG length (SOI..EOI incl).
static long GetJpegLenFromHeader(const unsigned char* h)
{
    return ((long)h[8] << 24) | ((long)h[9] << 16) | ((long)h[10] << 8) | (long)h[11];
}

class CrmThumb : public IThumbnailProvider, public IInitializeWithStream
{
public:
    CrmThumb() : _ref(1), _pstream(0) {}
    virtual ~CrmThumb() { if (_pstream) _pstream->Release(); }

    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) {
        if (!ppv) return E_POINTER;
        if (riid == IID_IUnknown) { *ppv = static_cast<IThumbnailProvider*>(this); AddRef(); return S_OK; }
        if (riid == IID_IThumbnailProvider) { *ppv = static_cast<IThumbnailProvider*>(this); AddRef(); return S_OK; }
        if (riid == IID_IInitializeWithStream) { *ppv = static_cast<IInitializeWithStream*>(this); AddRef(); return S_OK; }
        *ppv = 0; return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() { return InterlockedIncrement(&_ref); }
    ULONG STDMETHODCALLTYPE Release() { long r = InterlockedDecrement(&_ref); if (r == 0) delete this; return r; }

    HRESULT STDMETHODCALLTYPE GetThumbnail(UINT cx, HBITMAP* phbmp, WTS_ALPHATYPE* pdwAlpha) {
        if (!phbmp) return E_POINTER;
        *phbmp = 0;
        if (pdwAlpha) *pdwAlpha = WTSAT_RGB;
        if (!_pstream) return E_FAIL;

        const long HEAD_WIN = 512 * 1024;
        std::vector<unsigned char> head(HEAD_WIN);
        _pstream->Seek(LARGE_INTEGER{0}, STREAM_SEEK_SET, 0);
        unsigned long got = 0;
        HRESULT hr = _pstream->Read(head.data(), HEAD_WIN, &got);
        if (FAILED(hr)) return hr;
        long headLen = (long)got;
        if (headLen <= 20) return E_FAIL;

        int soi = FindSoiAfterThmb(head.data(), headLen);
        if (soi < 0) return E_FAIL;
        const unsigned char* header = head.data() + soi - 16;
        long jpegLen = GetJpegLenFromHeader(header);
        if (jpegLen <= 0) return E_FAIL;

        std::vector<unsigned char> jpeg;
        long remaining = headLen - soi;
        if (jpegLen <= remaining) {
            jpeg.assign(head.begin() + soi, head.begin() + soi + jpegLen);
        } else {
            jpeg.resize(jpegLen);
            memcpy(jpeg.data(), head.data() + soi, remaining);
            _pstream->Seek(LARGE_INTEGER{0}, STREAM_SEEK_CUR, 0);
            unsigned long rd = 0;
            hr = _pstream->Read(jpeg.data() + remaining, (ULONG)(jpegLen - remaining), &rd);
            if (FAILED(hr) || (long)rd != jpegLen - remaining) return E_FAIL;
        }
        if ((long)jpeg.size() != jpegLen) return E_FAIL;

        HBITMAP hbm = 0;
        hr = DecodeJpegToHBitmap(jpeg.data(), (ULONG)jpeg.size(), cx, &hbm);
        if (FAILED(hr) || !hbm) return hr;
        *phbmp = hbm;
        return S_OK;
    }

    HRESULT STDMETHODCALLTYPE Initialize(IStream* pstream, DWORD grfMode) {
        if (!pstream) return E_POINTER;
        if (_pstream) { _pstream->Release(); _pstream = 0; }
        _pstream = pstream; _pstream->AddRef();
        return S_OK;
    }

private:
    long _ref;
    IStream* _pstream;

    static HRESULT DecodeJpegToHBitmap(const unsigned char* data, ULONG len, UINT cx, HBITMAP* phbmp) {
        if (!data || len == 0 || !phbmp) return E_INVALIDARG;
        *phbmp = 0;
        Gdiplus::Bitmap* bmp = 0;
        IStream* stm = 0;
        HRESULT hr = E_FAIL;
        if (CreateStreamOnHGlobal(0, TRUE, &stm) == S_OK) {
            unsigned long wrote = 0;
            if (SUCCEEDED(stm->Write(data, len, &wrote)) && (long)wrote == (long)len) {
                stm->Seek(LARGE_INTEGER{0}, STREAM_SEEK_SET, 0);
                bmp = Gdiplus::Bitmap::FromStream(stm);
                if (bmp && bmp->GetLastStatus() == (Gdiplus::Status)0) {
                    int w = (int)bmp->GetWidth();
                    int h = (int)bmp->GetHeight();
                    int outW = (cx > 0) ? (int)cx : w;
                    int outH = (w > 0) ? MulDiv(h, outW, w) : h;
                    if (outH <= 0) outH = h;
                    if (outW <= 0) outW = w;

                    typedef Gdiplus::Bitmap BmpType;
                    BmpType* target = new BmpType(outW, outH, PixelFormat32bppARGB);
                    if (target && target->GetLastStatus() == (Gdiplus::Status)0) {
                        { Gdiplus::Graphics gfx(target);
                          gfx.SetInterpolationMode(Gdiplus::InterpolationModeHighQualityBicubic);
                          gfx.DrawImage(bmp, 0, 0, outW, outH); }
                        hr = ArgbBitmapToHBitmap(target, phbmp);
                        delete target;
                    }
                }
                if (bmp) delete bmp;
            }
            stm->Release();
        }
        return hr;
    }

    static HRESULT ArgbBitmapToHBitmap(Gdiplus::Bitmap* bmp, HBITMAP* phbmp) {
        *phbmp = 0;
        int w = (int)bmp->GetWidth();
        int h = (int)bmp->GetHeight();
        if (w <= 0 || h <= 0) return E_FAIL;
        Gdiplus::Rect rc(0, 0, w, h);
        Gdiplus::BitmapData bd;
        if (bmp->LockBits(&rc, Gdiplus::ImageLockModeRead, PixelFormat32bppARGB, &bd) != 0)
            return E_FAIL;
        BITMAPINFO bmi = {0};
        bmi.bmiHeader.biSize = sizeof(BITMAPINFOHEADER);
        bmi.bmiHeader.biWidth = w;
        bmi.bmiHeader.biHeight = -h; // top-down
        bmi.bmiHeader.biPlanes = 1;
        bmi.bmiHeader.biBitCount = 32;
        bmi.bmiHeader.biCompression = BI_RGB;
        void* bits = 0;
        HDC screen = GetDC(0);
        HDC memdc = CreateCompatibleDC(screen);
        HBITMAP hbm = CreateDIBSection(memdc, &bmi, DIB_RGB_COLORS, &bits, 0, 0);
        bmp->UnlockBits(&bd);
        if (hbm && bits) {
            // Copy scanlines from bd.Scan0 (stride bd.Stride) into the top-down DIB.
            unsigned char* dst = (unsigned char*)bits;
            for (int y = 0; y < h; ++y) {
                CopyMemory(dst + (long)y * w * 4, (unsigned char*)bd.Scan0 + (long)y * bd.Stride, (SIZE_T)w * 4);
            }
            *phbmp = hbm;
        }
        if (hbm && !*phbmp) DeleteObject(hbm);
        if (memdc) DeleteDC(memdc);
        if (screen) ReleaseDC(0, screen);
        return *phbmp ? S_OK : E_FAIL;
    }
};

class CrmClassFactory : public IClassFactory
{
public:
    CrmClassFactory() : _ref(1) {}
    HRESULT STDMETHODCALLTYPE QueryInterface(REFIID riid, void** ppv) {
        if (!ppv) return E_POINTER;
        if (riid == IID_IUnknown || riid == IID_IClassFactory) { *ppv = static_cast<IClassFactory*>(this); AddRef(); return S_OK; }
        *ppv = 0; return E_NOINTERFACE;
    }
    ULONG STDMETHODCALLTYPE AddRef() { return InterlockedIncrement(&_ref); }
    ULONG STDMETHODCALLTYPE Release() { long r = InterlockedDecrement(&_ref); if (r == 0) delete this; return r; }
    HRESULT STDMETHODCALLTYPE CreateInstance(IUnknown* pUnkOuter, REFIID riid, void** ppv) {
        if (pUnkOuter) return CLASS_E_NOAGGREGATION;
        CrmThumb* inst = new CrmThumb();
        if (!inst) return E_OUTOFMEMORY;
        HRESULT hr = inst->QueryInterface(riid, ppv);
        inst->Release();
        return hr;
    }
    HRESULT STDMETHODCALLTYPE LockServer(BOOL) { return S_OK; }
private:
    long _ref;
};

static long g_lock = 0;
STDAPI DllCanUnloadNow(void) { return g_lock == 0 ? S_OK : S_FALSE; }
STDAPI DllGetClassObject(REFCLSID rclsid, REFIID riid, void** ppv) {
    if (rclsid != CLSID_CrmThumb) return CLASS_E_CLASSNOTAVAILABLE;
    CrmClassFactory* f = new CrmClassFactory();
    if (!f) return E_OUTOFMEMORY;
    HRESULT hr = f->QueryInterface(riid, ppv);
    f->Release();
    return hr;
}

static HRESULT SetRegStr(HKEY root, const std::wstring& sub, const std::wstring& name, const std::wstring& val) {
    HKEY hkey = 0;
    LONG lr = RegCreateKeyExW(root, sub.c_str(), 0, 0, 0, KEY_ALL_ACCESS, 0, &hkey, 0);
    if (lr != ERROR_SUCCESS) return HRESULT_FROM_WIN32(lr);
    LONG lr2 = RegSetValueExW(hkey, name.c_str(), 0, REG_SZ, (const BYTE*)val.c_str(), (DWORD)((val.size()+1)*sizeof(wchar_t)));
    RegCloseKey(hkey);
    return lr2 == ERROR_SUCCESS ? S_OK : HRESULT_FROM_WIN32(lr2);
}

STDAPI DllRegisterServer(void) {
    HMODULE hm = nullptr;
    GetModuleHandleExW(GET_MODULE_HANDLE_EX_FLAG_FROM_ADDRESS | GET_MODULE_HANDLE_EX_FLAG_UNCHANGED_REFCOUNT, (LPCWSTR)&DllRegisterServer, &hm);
    wchar_t path[MAX_PATH] = {0};
    DWORD n = GetModuleFileNameW(hm, path, MAX_PATH);
    std::wstring dll(path, n);
    std::wstring clsid = L"{5B6E7D8C-0A1B-4C2D-9E3F-4A5B6C7D8E9F}";
    std::wstring thumb = L"{e357fccd-a995-4576-b01f-234630154e96}";
    std::wstring base = L"Software\\Classes\\CLSID\\" + clsid;
    HRESULT hr = SetRegStr(HKEY_CURRENT_USER, base, L"", dll);
    if (FAILED(hr)) return hr;
    hr = SetRegStr(HKEY_CURRENT_USER, base + L"\\InprocServer32", L"", dll);
    if (FAILED(hr)) return hr;
    hr = SetRegStr(HKEY_CURRENT_USER, base + L"\\InprocServer32", L"ThreadingModel", L"Both");
    if (FAILED(hr)) return hr;
    return SetRegStr(HKEY_CURRENT_USER, L"Software\\Classes\\SystemFileAssociations\\.crm\\ShellEx\\" + thumb, L"", clsid);
}
STDAPI DllUnregisterServer(void) {
    std::wstring clsid = L"{5B6E7D8C-0A1B-4C2D-9E3F-4A5B6C7D8E9F}";
    std::wstring thumb = L"{e357fccd-a995-4576-b01f-234630154e96}";
    RegDeleteTreeW(HKEY_CURRENT_USER, (L"Software\\Classes\\CLSID\\" + clsid).c_str());
    RegDeleteTreeW(HKEY_CURRENT_USER, (L"Software\\Classes\\SystemFileAssociations\\.crm\\ShellEx\\" + thumb).c_str());
    return S_OK;
}

static ULONG_PTR g_gdiplusToken = 0;
static BOOL g_gdiplusInited = FALSE;

BOOL WINAPI DllMain(HINSTANCE hinst, DWORD reason, LPVOID) {
    if (reason == DLL_PROCESS_ATTACH) {
        DisableThreadLibraryCalls(hinst);
        if (!g_gdiplusInited) {
            Gdiplus::GdiplusStartupInput gsi;
            if (Gdiplus::GdiplusStartup(&g_gdiplusToken, &gsi, 0) == Gdiplus::Ok)
                g_gdiplusInited = TRUE;
        }
    } else if (reason == DLL_PROCESS_DETACH) {
        if (g_gdiplusInited) { Gdiplus::GdiplusShutdown(g_gdiplusToken); g_gdiplusInited = FALSE; }
    }
    return TRUE;
}