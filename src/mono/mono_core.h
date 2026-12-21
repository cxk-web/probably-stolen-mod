#pragma once
// Dynamic Unity Mono C API wrapper for Probably Stolen (mono-2.0-bdwgc.dll).
// All invocation / mutation helpers MUST be called on Unity's main thread.
#ifndef WIN32_LEAN_AND_MEAN
#define WIN32_LEAN_AND_MEAN
#endif
#include <windows.h>
#include <cstdint>
#include <cstdio>
#include <cstring>
#include <string>
#include <vector>
#include <unordered_map>

namespace sk_mono {

// Opaque Mono runtime types
struct MonoDomain;
struct MonoAssembly;
struct MonoImage;
struct MonoClass;
struct MonoClassField;
struct MonoMethod;
struct MonoMethodSignature;
struct MonoProperty;
struct MonoType;
struct MonoVTable;
struct MonoObject;
struct MonoString;
struct MonoArray;
struct MonoThread;
struct MonoException;

using GFunc = void (*)(void* data, void* user_data);

// Mono type encoding constants
enum MonoTypeEnum : int {
    MONO_TYPE_END        = 0x00,
    MONO_TYPE_VOID       = 0x01,
    MONO_TYPE_BOOLEAN    = 0x02,
    MONO_TYPE_CHAR       = 0x03,
    MONO_TYPE_I1         = 0x04,
    MONO_TYPE_U1         = 0x05,
    MONO_TYPE_I2         = 0x06,
    MONO_TYPE_U2         = 0x07,
    MONO_TYPE_I4         = 0x08,
    MONO_TYPE_U4         = 0x09,
    MONO_TYPE_I8         = 0x0a,
    MONO_TYPE_U8         = 0x0b,
    MONO_TYPE_R4         = 0x0c,
    MONO_TYPE_R8         = 0x0d,
    MONO_TYPE_STRING     = 0x0e,
    MONO_TYPE_VALUETYPE  = 0x11,
    MONO_TYPE_CLASS      = 0x12,
    MONO_TYPE_SZARRAY    = 0x1d,
};

struct MonoApi {
    HMODULE hMono = nullptr;
    bool ready = false;

    MonoDomain*     (*get_root_domain)() = nullptr;
    MonoDomain*     (*domain_get)() = nullptr;
    MonoThread*     (*thread_attach)(MonoDomain*) = nullptr;
    MonoThread*     (*thread_current)() = nullptr;
    void            (*assembly_foreach)(GFunc, void*) = nullptr;
    MonoImage*      (*assembly_get_image)(MonoAssembly*) = nullptr;
    const char*     (*image_get_name)(MonoImage*) = nullptr;

    MonoClass*      (*class_from_name)(MonoImage*, const char*, const char*) = nullptr;
    MonoClassField* (*class_get_field_from_name)(MonoClass*, const char*) = nullptr;
    MonoMethod*     (*class_get_method_from_name)(MonoClass*, const char*, int) = nullptr;
    MonoProperty*   (*class_get_property_from_name)(MonoClass*, const char*) = nullptr;
    MonoClassField* (*class_get_fields)(MonoClass*, void**) = nullptr;
    MonoMethod*     (*class_get_methods)(MonoClass*, void**) = nullptr;
    MonoClass*      (*class_get_parent)(MonoClass*) = nullptr;
    const char*     (*class_get_name)(MonoClass*) = nullptr;
    const char*     (*class_get_namespace)(MonoClass*) = nullptr;
    MonoVTable*     (*class_vtable)(MonoDomain*, MonoClass*) = nullptr;
    MonoClass*      (*class_get_element_class)(MonoClass*) = nullptr;
    int32_t         (*class_array_element_size)(MonoClass*) = nullptr;
    uint32_t        (*class_get_flags)(MonoClass*) = nullptr;
    void            (*runtime_class_init)(MonoVTable*) = nullptr;

    const char*     (*field_get_name)(MonoClassField*) = nullptr;
    uint32_t        (*field_get_flags)(MonoClassField*) = nullptr;
    int32_t         (*field_get_offset)(MonoClassField*) = nullptr;
    MonoType*       (*field_get_type)(MonoClassField*) = nullptr;
    void            (*field_get_value)(MonoObject*, MonoClassField*, void*) = nullptr;
    void            (*field_set_value)(MonoObject*, MonoClassField*, void*) = nullptr;
    void            (*field_static_get_value)(MonoVTable*, MonoClassField*, void*) = nullptr;
    void            (*field_static_set_value)(MonoVTable*, MonoClassField*, void*) = nullptr;

    const char*     (*method_get_name)(MonoMethod*) = nullptr;
    uint32_t        (*method_get_flags)(MonoMethod*, uint32_t*) = nullptr;
    MonoMethodSignature* (*method_signature)(MonoMethod*) = nullptr;
    uint32_t        (*signature_get_param_count)(MonoMethodSignature*) = nullptr;
    MonoType*       (*signature_get_params)(MonoMethodSignature*, void**) = nullptr;
    MonoMethod*     (*property_get_get_method)(MonoProperty*) = nullptr;
    MonoMethod*     (*property_get_set_method)(MonoProperty*) = nullptr;

    int             (*type_get_type)(MonoType*) = nullptr;
    char*           (*type_get_name)(MonoType*) = nullptr;

    MonoObject*     (*runtime_invoke)(MonoMethod*, void*, void**, MonoObject**) = nullptr;
    void*           (*object_unbox)(MonoObject*) = nullptr;
    MonoObject*     (*object_new)(MonoDomain*, MonoClass*) = nullptr;
    void            (*runtime_object_init)(MonoObject*) = nullptr;
    MonoClass*      (*object_get_class)(MonoObject*) = nullptr;

    MonoString*     (*string_new)(MonoDomain*, const char*) = nullptr;
    char*           (*string_to_utf8)(MonoString*) = nullptr;
    void            (*free_mem)(void*) = nullptr;

    uint32_t        (*gchandle_new)(MonoObject*, int) = nullptr;
    MonoObject*     (*gchandle_get_target)(uint32_t) = nullptr;
    void            (*gchandle_free)(uint32_t) = nullptr;

    uintptr_t       (*array_length)(MonoArray*) = nullptr;
    char*           (*array_addr_with_size)(MonoArray*, int, uintptr_t) = nullptr;

    MonoDomain* domain = nullptr;
    MonoImage* imgGame = nullptr;      // Assembly-CSharp
    MonoImage* imgUnity = nullptr;     // UnityEngine.CoreModule
    MonoImage* imgCore = nullptr;      // mscorlib

    std::unordered_map<std::string, MonoClass*> classCache;
    std::unordered_map<std::string, MonoMethod*> methodCache;
    std::string lastError;
    uint64_t excCount = 0;

    template <typename T>
    bool Bind(T& fn, const char* name) {
        FARPROC p = GetProcAddress(hMono, name);
        if (!p) {
            lastError = std::string("Missing export: ") + name;
            return false;
        }
        fn = reinterpret_cast<T>(reinterpret_cast<void*>(p));
        return true;
    }

    static void AssemblyEnumCb(void* data, void* userData) {
        auto* self = static_cast<MonoApi*>(userData);
        auto* asmPtr = static_cast<MonoAssembly*>(data);
        if (!asmPtr || !self->assembly_get_image || !self->image_get_name) return;
        MonoImage* img = self->assembly_get_image(asmPtr);
        if (!img) return;
        const char* nm = self->image_get_name(img);
        if (!nm) return;
        if (strcmp(nm, "Assembly-CSharp") == 0) self->imgGame = img;
        else if (strcmp(nm, "UnityEngine.CoreModule") == 0) self->imgUnity = img;
        else if (strcmp(nm, "mscorlib") == 0) self->imgCore = img;
    }

    bool Init() {
        if (ready) return true;
        hMono = GetModuleHandleW(L"mono-2.0-bdwgc.dll");
        if (!hMono) { lastError = "mono-2.0-bdwgc.dll not loaded"; return false; }

        bool ok = true;
        ok &= Bind(get_root_domain, "mono_get_root_domain");
        ok &= Bind(domain_get, "mono_domain_get");
        ok &= Bind(thread_attach, "mono_thread_attach");
        ok &= Bind(thread_current, "mono_thread_current");
        ok &= Bind(assembly_foreach, "mono_assembly_foreach");
        ok &= Bind(assembly_get_image, "mono_assembly_get_image");
        ok &= Bind(image_get_name, "mono_image_get_name");
        ok &= Bind(class_from_name, "mono_class_from_name");
        ok &= Bind(class_get_field_from_name, "mono_class_get_field_from_name");
        ok &= Bind(class_get_method_from_name, "mono_class_get_method_from_name");
        ok &= Bind(class_get_property_from_name, "mono_class_get_property_from_name");
        ok &= Bind(class_get_fields, "mono_class_get_fields");
        ok &= Bind(class_get_methods, "mono_class_get_methods");
        ok &= Bind(class_get_parent, "mono_class_get_parent");
        ok &= Bind(class_get_name, "mono_class_get_name");
        ok &= Bind(class_get_namespace, "mono_class_get_namespace");
        ok &= Bind(class_vtable, "mono_class_vtable");
        ok &= Bind(class_get_element_class, "mono_class_get_element_class");
        ok &= Bind(class_array_element_size, "mono_class_array_element_size");
        Bind(class_get_flags, "mono_class_get_flags");
        Bind(runtime_class_init, "mono_runtime_class_init");
        ok &= Bind(field_get_name, "mono_field_get_name");
        ok &= Bind(field_get_flags, "mono_field_get_flags");
        ok &= Bind(field_get_offset, "mono_field_get_offset");
        ok &= Bind(field_get_type, "mono_field_get_type");
        ok &= Bind(field_get_value, "mono_field_get_value");
        ok &= Bind(field_set_value, "mono_field_set_value");
        ok &= Bind(field_static_get_value, "mono_field_static_get_value");
        ok &= Bind(field_static_set_value, "mono_field_static_set_value");
        ok &= Bind(method_get_name, "mono_method_get_name");
        Bind(method_get_flags, "mono_method_get_flags");
        Bind(method_signature, "mono_method_signature");
        Bind(signature_get_param_count, "mono_signature_get_param_count");
        Bind(signature_get_params, "mono_signature_get_params");
        Bind(property_get_get_method, "mono_property_get_get_method");
        Bind(property_get_set_method, "mono_property_get_set_method");
        ok &= Bind(type_get_type, "mono_type_get_type");
        ok &= Bind(type_get_name, "mono_type_get_name");
        ok &= Bind(runtime_invoke, "mono_runtime_invoke");
        ok &= Bind(object_unbox, "mono_object_unbox");
        ok &= Bind(object_new, "mono_object_new");
        ok &= Bind(runtime_object_init, "mono_runtime_object_init");
        ok &= Bind(object_get_class, "mono_object_get_class");
        ok &= Bind(string_new, "mono_string_new");
        ok &= Bind(string_to_utf8, "mono_string_to_utf8");
        ok &= Bind(free_mem, "mono_free");
        ok &= Bind(gchandle_new, "mono_gchandle_new");
        ok &= Bind(gchandle_get_target, "mono_gchandle_get_target");
        ok &= Bind(gchandle_free, "mono_gchandle_free");
        ok &= Bind(array_length, "mono_array_length");
        ok &= Bind(array_addr_with_size, "mono_array_addr_with_size");
        if (!ok) return false;

        domain = get_root_domain();
        if (!domain) { lastError = "mono_get_root_domain returned null"; return false; }
        assembly_foreach(&MonoApi::AssemblyEnumCb, this);
        if (!imgGame) { lastError = "Assembly-CSharp image not found"; return false; }
        ready = true;
        return true;
    }

    MonoClass* FindClass(MonoImage* img, const char* ns, const char* name) {
        if (!ready || !img || !name) return nullptr;
        std::string key;
        key.reserve(64);
        key += (img == imgGame) ? "G:" : ((img == imgUnity) ? "U:" : "C:");
        if (ns && *ns) { key += ns; key += "."; }
        key += name;
        auto it = classCache.find(key);
        if (it != classCache.end()) return it->second;
        MonoClass* k = class_from_name(img, ns ? ns : "", name);
        classCache[key] = k;
        return k;
    }

    MonoClass* GameClass(const char* name, const char* ns = "") {
        return FindClass(imgGame, ns, name);
    }

    MonoClass* UnityClass(const char* name, const char* ns = "UnityEngine") {
        return FindClass(imgUnity, ns, name);
    }

    MonoClassField* FindField(MonoClass* klass, const char* name) {
        for (MonoClass* k = klass; k; k = class_get_parent(k)) {
            MonoClassField* f = class_get_field_from_name(k, name);
            if (f) return f;
        }
        return nullptr;
    }

    MonoMethod* FindMethod(MonoClass* klass, const char* name, int paramCount = -1) {
        for (MonoClass* k = klass; k; k = class_get_parent(k)) {
            MonoMethod* m = class_get_method_from_name(k, name, paramCount);
            if (m) return m;
        }
        return nullptr;
    }

    // Exact overload resolver with caching: matches parameter count AND each parameter's MonoTypeEnum kind
    // (pass -1 in paramKinds[i] as a wildcard).
    MonoMethod* FindMethodExact(MonoClass* klass, const char* name, int argc, const int* paramKinds) {
        if (!klass || !name) return nullptr;
        char kbuf[192];
        int n = snprintf(kbuf, sizeof(kbuf), "%p:%s:%d:", (void*)klass, name, argc);
        if (paramKinds && argc > 0 && n > 0 && n < (int)sizeof(kbuf) - 16) {
            for (int i = 0; i < argc && n < (int)sizeof(kbuf) - 4; ++i) {
                n += snprintf(kbuf + n, sizeof(kbuf) - n, "%d,", paramKinds[i]);
            }
        }
        auto it = methodCache.find(kbuf);
        if (it != methodCache.end()) return it->second;

        MonoMethod* found = nullptr;
        if (!method_signature || !signature_get_param_count || !signature_get_params) {
            found = FindMethod(klass, name, argc);
        } else {
            for (MonoClass* k = klass; k && !found; k = class_get_parent(k)) {
                void* iter = nullptr;
                MonoMethod* m = nullptr;
                while ((m = class_get_methods(k, &iter)) != nullptr) {
                    const char* mn = method_get_name(m);
                    if (!mn || strcmp(mn, name) != 0) continue;
                    MonoMethodSignature* sig = method_signature(m);
                    if (!sig) continue;
                    if ((int)signature_get_param_count(sig) != argc) continue;
                    if (!paramKinds || argc == 0) { found = m; break; }
                    void* piter = nullptr;
                    bool match = true;
                    for (int i = 0; i < argc; ++i) {
                        MonoType* pt = signature_get_params(sig, &piter);
                        if (!pt) { match = false; break; }
                        if (paramKinds[i] >= 0 && type_get_type(pt) != paramKinds[i]) {
                            match = false;
                            break;
                        }
                    }
                    if (match) { found = m; break; }
                }
            }
        }
        methodCache[kbuf] = found;
        return found;
    }

    // Convenience: find non-generic 1-arg string method (avoids IsTag<T> etc.)
    MonoMethod* FindMethodStr1(MonoClass* klass, const char* name) {
        const int kinds[1] = { MONO_TYPE_STRING };
        return FindMethodExact(klass, name, 1, kinds);
    }

    MonoVTable* GetVTable(MonoClass* klass) {
        if (!ready || !klass || !domain) return nullptr;
        MonoVTable* vt = class_vtable(domain, klass);
        return vt;
    }

    std::string GetTypeName(MonoType* t) {
        if (!t) return "<null>";
        char* s = type_get_name(t);
        if (!s) return "<unknown>";
        std::string out(s);
        free_mem(s);
        return out;
    }

    std::string GetString(MonoString* s) {
        if (!s) return {};
        char* u = string_to_utf8(s);
        if (!u) return {};
        std::string out(u);
        free_mem(u);
        return out;
    }

    MonoString* NewString(const char* utf8) {
        if (!ready || !domain) return nullptr;
        return string_new(domain, utf8 ? utf8 : "");
    }

    std::string FormatException(MonoObject* exc) {
        if (!exc) return {};
        MonoClass* ek = object_get_class(exc);
        std::string res = ek ? class_get_name(ek) : "Exception";
        MonoClassField* mf = ek ? FindField(ek, "_message") : nullptr;
        if (mf) {
            MonoString* ms = nullptr;
            field_get_value(exc, mf, &ms);
            if (ms) {
                res += ": ";
                res += GetString(ms);
            }
        }
        return res;
    }

    MonoObject* Invoke(MonoMethod* m, void* instance, void** params = nullptr, std::string* outErr = nullptr) {
        if (!ready || !m) {
            if (outErr) *outErr = "null method";
            return nullptr;
        }
        MonoObject* exc = nullptr;
        MonoObject* ret = runtime_invoke(m, instance, params, &exc);
        if (exc) {
            excCount++;
            std::string msg = FormatException(exc);
            lastError = msg;
            if (outErr) *outErr = msg;
            return nullptr;
        }
        return ret;
    }

    template <typename T>
    bool GetFieldVal(MonoObject* obj, const char* name, T& out) {
        if (!obj || !name) return false;
        MonoClass* k = object_get_class(obj);
        if (!k) return false;
        MonoClassField* f = FindField(k, name);
        if (!f) return false;
        field_get_value(obj, f, &out);
        return true;
    }

    template <typename T>
    bool SetFieldVal(MonoObject* obj, const char* name, T val) {
        if (!obj || !name) return false;
        MonoClass* k = object_get_class(obj);
        if (!k) return false;
        MonoClassField* f = FindField(k, name);
        if (!f) return false;
        field_set_value(obj, f, &val);
        return true;
    }

    MonoObject* GetFieldObj(MonoObject* obj, const char* name) {
        MonoObject* out = nullptr;
        if (!GetFieldVal<MonoObject*>(obj, name, out)) return nullptr;
        return out;
    }

    bool SetFieldObj(MonoObject* obj, const char* name, MonoObject* val) {
        // In Mono C API, mono_field_set_value expects the MonoObject* directly for reference types
        // (NOT &val — passing &val writes a dangling stack pointer into the managed heap!).
        if (!obj || !name) return false;
        MonoClass* k = object_get_class(obj);
        if (!k) return false;
        MonoClassField* f = FindField(k, name);
        if (!f) return false;
        field_set_value(obj, f, val);
        return true;
    }

    std::string GetFieldStr(MonoObject* obj, const char* name) {
        MonoObject* so = GetFieldObj(obj, name);
        if (!so) return {};
        return GetString(reinterpret_cast<MonoString*>(so));
    }

    bool SetFieldStr(MonoObject* obj, const char* name, const char* utf8) {
        if (!obj || !name) return false;
        return SetFieldObj(obj, name, reinterpret_cast<MonoObject*>(NewString(utf8)));
    }

    template <typename T>
    bool GetStaticVal(MonoClass* k, const char* name, T& out) {
        if (!k || !name) return false;
        MonoClassField* f = FindField(k, name);
        if (!f) return false;
        MonoVTable* vt = GetVTable(k);
        if (!vt) return false;
        field_static_get_value(vt, f, &out);
        return true;
    }

    template <typename T>
    bool SetStaticVal(MonoClass* k, const char* name, T val) {
        if (!k || !name) return false;
        MonoClassField* f = FindField(k, name);
        if (!f) return false;
        MonoVTable* vt = GetVTable(k);
        if (!vt) return false;
        field_static_set_value(vt, f, &val);
        return true;
    }

    MonoObject* GetStaticObj(MonoClass* k, const char* name) {
        MonoObject* out = nullptr;
        if (!GetStaticVal<MonoObject*>(k, name, out)) return nullptr;
        return out;
    }

    // Safe List<T> reader via runtime field lookup (never hardcodes offsets).
    bool ReadListObjects(MonoObject* listObj, std::vector<MonoObject*>& out) {
        out.clear();
        if (!listObj) return false;
        MonoClass* lk = object_get_class(listObj);
        if (!lk) return false;
        MonoClassField* fItems = FindField(lk, "_items");
        MonoClassField* fSize = FindField(lk, "_size");
        if (!fItems || !fSize) return false;
        int32_t sz = 0;
        MonoArray* arr = nullptr;
        field_get_value(listObj, fSize, &sz);
        field_get_value(listObj, fItems, &arr);
        if (!arr || sz <= 0) return true;
        uintptr_t cap = array_length(arr);
        if ((uintptr_t)sz > cap) sz = (int32_t)cap;
        if (sz > 50000) sz = 50000;
        out.reserve((size_t)sz);
        for (int32_t i = 0; i < sz; ++i) {
            MonoObject** slot = reinterpret_cast<MonoObject**>(array_addr_with_size(arr, (int)sizeof(MonoObject*), (uintptr_t)i));
            out.push_back(slot ? *slot : nullptr);
        }
        return true;
    }

    bool ReadArrayObjects(MonoArray* arr, std::vector<MonoObject*>& out) {
        out.clear();
        if (!arr) return false;
        uintptr_t len = array_length(arr);
        if (len > 50000) len = 50000;
        out.reserve((size_t)len);
        for (uintptr_t i = 0; i < len; ++i) {
            MonoObject** slot = reinterpret_cast<MonoObject**>(array_addr_with_size(arr, (int)sizeof(MonoObject*), i));
            out.push_back(slot ? *slot : nullptr);
        }
        return true;
    }

    // Clear a C# List<T> via Clear() method safely.
    bool ClearList(MonoObject* listObj) {
        if (!listObj) return false;
        MonoClass* lk = object_get_class(listObj);
        if (!lk) return false;
        MonoMethod* mClear = FindMethod(lk, "Clear", 0);
        if (!mClear) return false;
        std::string err;
        Invoke(mClear, listObj, nullptr, &err);
        return err.empty();
    }

    // Check UnityEngine.Object native pointer (m_CachedPtr) liveness before touching MonoBehaviour/UI.
    bool IsUnityObjAlive(MonoObject* obj) {
        if (!obj) return false;
        intptr_t cached = 0;
        if (GetFieldVal<intptr_t>(obj, "m_CachedPtr", cached)) {
            return cached != 0;
        }
        return true;
    }

    // Safe GC handle wrapper for cross-frame managed object references.
    struct GcPin {
        MonoApi* api = nullptr;
        uint32_t handle = 0;

        void Reset(MonoApi* a = nullptr, MonoObject* obj = nullptr) {
            if (handle && api && api->ready) {
                api->gchandle_free(handle);
            }
            handle = 0;
            api = a;
            if (api && api->ready && obj) {
                handle = api->gchandle_new(obj, 0);
            }
        }
        MonoObject* Get() const {
            if (!handle || !api || !api->ready) return nullptr;
            return api->gchandle_get_target(handle);
        }
        bool Valid() const { return Get() != nullptr; }
    };

    // UTF-8 <-> UTF-16 helpers
    static std::wstring Utf8ToWide(const std::string& s) {
        if (s.empty()) return {};
        int n = MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0);
        if (n <= 0) return {};
        std::wstring out((size_t)n, L'\0');
        MultiByteToWideChar(CP_UTF8, 0, s.c_str(), (int)s.size(), &out[0], n);
        return out;
    }

    static std::string WideToUtf8(const std::wstring& s) {
        if (s.empty()) return {};
        int n = WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), nullptr, 0, nullptr, nullptr);
        if (n <= 0) return {};
        std::string out((size_t)n, '\0');
        WideCharToMultiByte(CP_UTF8, 0, s.c_str(), (int)s.size(), &out[0], n, nullptr, nullptr);
        return out;
    }
};

} // namespace sk_mono
