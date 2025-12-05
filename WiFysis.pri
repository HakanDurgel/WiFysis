win32:OS_DIR = win
unix:OS_DIR = linux

linux {
    CONFIG += link_pkgconfig
    PKGCONFIG += libnl-genl-3.0 libnl-3.0
}
