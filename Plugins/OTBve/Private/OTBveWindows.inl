// Included only by the Windows translation unit. Each segment is opened
// relative to a verified directory handle, including the selected root.
namespace {
std::wstring wideText(std::string_view text, UINT page) {
    if (text.empty() || text.size()>INT_MAX) return {};
    const int count=MultiByteToWideChar(page,MB_ERR_INVALID_CHARS,text.data(),int(text.size()),nullptr,0);
    if (count<=0) return {};
    std::wstring out(count,L'\0');
    if (MultiByteToWideChar(page,MB_ERR_INVALID_CHARS,text.data(),int(text.size()),out.data(),count)!=count) return {};
    return out;
}

bool winDecode(std::string_view text, std::string& out) {
    out.clear();
    if (text.empty()) return true;
    auto wide=wideText(text,932);
    if (wide.empty()) return false;
    int n=WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,wide.data(),int(wide.size()),nullptr,0,nullptr,nullptr);
    if (n<=0) return false;
    out.resize(n);
    return WideCharToMultiByte(CP_UTF8,WC_ERR_INVALID_CHARS,wide.data(),int(wide.size()),out.data(),n,nullptr,nullptr)==n;
}

struct FileGuard {
    HANDLE h=INVALID_HANDLE_VALUE;
    FileGuard()=default;
    FileGuard(const FileGuard&)=delete;
    ~FileGuard() { if (h!=INVALID_HANDLE_VALUE) CloseHandle(h); }
    HANDLE release() { auto result=h; h=INVALID_HANDLE_VALUE; return result; }
};

bool checkedOpen(HANDLE parent, std::string_view segment, bool dir, uint64_t serial,
                 FileGuard& out, BY_HANDLE_FILE_INFORMATION& info) {
    auto name=wideText(segment,CP_UTF8);
    if (name.empty() || name.size()>255 || name.back()==L'.' || name.back()==L' ' ||
        name.find_first_of(L"\\/:*?\"<>|~")!=std::wstring::npos || name.find(L'\0')!=std::wstring::npos) return false;
    UNICODE_STRING component{};
    component.Buffer=name.data();
    component.Length=component.MaximumLength=USHORT(name.size()*sizeof(wchar_t));
    OBJECT_ATTRIBUTES attrs{};
    attrs.Length=sizeof(attrs);
    attrs.RootDirectory=parent;
    attrs.ObjectName=&component;
    IO_STATUS_BLOCK io{};
    HANDLE next=nullptr;
    const ULONG options=FILE_OPEN_REPARSE_POINT | FILE_SYNCHRONOUS_IO_NONALERT |
        (dir ? FILE_DIRECTORY_FILE : FILE_NON_DIRECTORY_FILE);
    if (NtOpenFile(&next,GENERIC_READ|SYNCHRONIZE,&attrs,&io,FILE_SHARE_READ,options)<0) return false;
    out.h=next;
    return GetFileType(next)==FILE_TYPE_DISK && GetFileInformationByHandle(next,&info) &&
        !(info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT) && info.dwVolumeSerialNumber==serial &&
        bool(info.dwFileAttributes&FILE_ATTRIBUTE_DIRECTORY)==dir;
}

HANDLE openLocalRoot(std::string path, uint64_t& serial) {
    std::replace(path.begin(),path.end(),'\\','/');
    if (path.size()<3 || path.substr(1,2)!=":/" ||
        !((path[0]>='a' && path[0]<='z') || (path[0]>='A' && path[0]<='Z'))) return INVALID_HANDLE_VALUE;
    const wchar_t drive[]={wchar_t(path[0]),L':',L'\\',0};
    const UINT kind=GetDriveTypeW(drive);
    if (kind!=DRIVE_FIXED && kind!=DRIVE_REMOVABLE) return INVALID_HANDLE_VALUE;
    FileGuard root;
    root.h=CreateFileW(drive,GENERIC_READ,FILE_SHARE_READ|FILE_SHARE_WRITE,nullptr,OPEN_EXISTING,
                       FILE_FLAG_BACKUP_SEMANTICS|FILE_FLAG_OPEN_REPARSE_POINT,nullptr);
    BY_HANDLE_FILE_INFORMATION info{};
    if (root.h==INVALID_HANDLE_VALUE || !GetFileInformationByHandle(root.h,&info) ||
        (info.dwFileAttributes&FILE_ATTRIBUTE_REPARSE_POINT)) return INVALID_HANDLE_VALUE;
    serial=info.dwVolumeSerialNumber;
    size_t start=3;
    while (start<path.size()) {
        const auto end=path.find('/',start);
        FileGuard part;
        if (!checkedOpen(root.h,path.substr(start,end-start),true,serial,part,info)) return INVALID_HANDLE_VALUE;
        CloseHandle(root.h);
        root.h=part.release();
        if (end==std::string::npos) break;
        start=end+1;
    }
    return root.release();
}
}
