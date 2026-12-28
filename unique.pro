QT += core gui network widgets websockets

TARGET = Unique
TEMPLATE = app
CONFIG += c++11

CODECFORSRC = UTF-8
CODECFORTR  = UTF-8
win32-msvc*: QMAKE_CXXFLAGS += /utf-8
win32-g++: QMAKE_CXXFLAGS += -finput-charset=UTF-8 -fexec-charset=UTF-8

DESTDIR     = $$PWD/bin
# The Windows build keeps its objects in build/: a Linux build must not reuse
# them (MinGW .o files cannot be linked into an ELF binary), so unix builds put
# their objects next to their own Makefile.
unix:!macx {
    # A Linux build must never drop its ELF binary into bin/: that directory is
    # the 32-bit Windows runtime, and installer/pack-deb.sh packs bin-ubuntu/Unique.
    DESTDIR     = $$PWD/bin-ubuntu
    OBJECTS_DIR = $$OUT_PWD/obj
    MOC_DIR     = $$OUT_PWD/moc
    RCC_DIR     = $$OUT_PWD/rcc
    UI_DIR      = $$OUT_PWD/ui
} else {
    OBJECTS_DIR = $$PWD/build/obj
    MOC_DIR     = $$PWD/build/moc
    RCC_DIR     = $$PWD/build/rcc
    UI_DIR      = $$PWD/build/ui
}

INCLUDEPATH += $$PWD/src
INCLUDEPATH += $$PWD/third_party/libvterm/include

# libvterm is C99 (vendored MIT, third_party/libvterm).
win32-g++|unix: QMAKE_CFLAGS += -std=c99
win32-msvc*: QMAKE_CFLAGS += /std:c11

HEADERS += \
    src/agent.h \
    src/agenttool.h \
    src/toolrunner.h \
    src/appicons.h \
    src/applocale.h \
    src/aboutdialog.h \
    src/licensedialog.h \
    src/debugwindow.h \
    src/idgen.h \
    src/appsettings.h \
    src/checkstyle.h \
    src/toollimits.h \
    src/appversion.h \
    src/balancedialog.h \
    src/blitzprojects.h \
    src/browserlauncher.h \
    src/browserlocator.h \
    src/browsertools.h \
    src/cdpclient.h \
    src/cdpsession.h \
    src/chatsession.h \
    src/composerinput.h \
    src/requesthistory.h \
    src/contextoptimizer.h \
    src/conversationwidget.h \
    src/debugagenttools.h \
    src/docktitlebar.h \
    src/filechangestore.h \
    src/graphthumb.h \
    src/deepseekclient.h \
    src/groqclient.h \
    src/journalwidget.h \
    src/helpstore.h \
    src/helpwindow.h \
    src/hotkeys.h \
    src/knowledgestore.h \
    src/logoactivity.h \
    src/llmclient.h \
    src/llmnetworkworker.h \
    src/autocomplete.h \
    src/autocompleteprefix.h \
    src/autocompleteclean.h \
    src/localserver.h \
    src/modelstore.h \
    src/llmtypes.h \
    src/lookuptools.h \
    src/inflate.h \
    src/pdftext.h \
    src/pdfpage.h \
    src/mainwindow.h \
    src/mcphub.h \
    src/mcpcontroltool.h \
    src/markdownformatter.h \
    src/pathlinker.h \
    src/modalityapi.h \
    src/modalitytools.h \
    src/modelcapabilities.h \
    src/modelprofilepresets.h \
    src/openaicompatibleclient.h \
    src/projectbrief.h \
    src/projectfiletools.h \
    src/projecttreedock.h \
    src/projecttreemodel.h \
    src/usagestatswidget.h \
    src/projectworkspace.h \
    src/projectcontext.h \
    src/qwencloudclient.h \
    src/secretbox.h \
    src/settingspage.h \
    src/settingstools.h \
    src/speechinput.h \
    src/teamschemaeditor.h \
    src/toolcatalog.h \
    src/toolplugin.h \
    src/updatechecker.h \
    src/vcsrepo.h \
    src/windowchrome.h \
    src/worker.h \
    src/workergraphwidget.h \
    src/workerschema.h \
    src/workermanager.h \
    src/workertools.h \
    src/ptyprocess.h \
    src/runcommandutil.h \
    src/terminalscreen.h \
    src/shellwindow.h \
    src/workertypes.h
    \
SOURCES += \
    src/agent.cpp \
    src/appicons.cpp \
    src/aboutdialog.cpp \
    src/licensedialog.cpp \
    src/debugwindow.cpp \
    src/idgen.cpp \
    src/applocale.cpp \
    src/appsettings.cpp \
    src/checkstyle.cpp \
    src/toollimits.cpp \
    src/balancedialog.cpp \
    src/blitzprojects.cpp \
    src/browserlauncher.cpp \
    src/browserlocator.cpp \
    src/browsertools.cpp \
    src/cdpclient.cpp \
    src/cdpsession.cpp \
    src/chatsession.cpp \
    src/composerinput.cpp \
    src/requesthistory.cpp \
    src/contextoptimizer.cpp \
    src/conversationwidget.cpp \
    src/debugagenttools.cpp \
    src/docktitlebar.cpp \
    src/filechangestore.cpp \
    src/graphthumb.cpp \
    src/deepseekclient.cpp \
    src/groqclient.cpp \
    src/journalwidget.cpp \
    src/helpstore.cpp \
    src/helpwindow.cpp \
    src/hotkeys.cpp \
    src/knowledgestore.cpp \
    src/logoactivity.cpp \
    src/llmclient.cpp \
    src/lookuptools.cpp \
    src/inflate.cpp \
    src/pdftext.cpp \
    src/pdfpage.cpp \
    src/llmnetworkworker.cpp \
    src/autocomplete.cpp \
    src/localserver.cpp \
    src/modelstore.cpp \
    src/main.cpp \
    src/mcphub.cpp \
    src/mcpcontroltool.cpp \
    src/mainwindow.cpp \
    src/markdownformatter.cpp \
    src/pathlinker.cpp \
    src/modalityapi.cpp \
    src/modalitytools.cpp \
    src/modelcapabilities.cpp \
    src/modelprofilepresets.cpp \
    src/openaicompatibleclient.cpp \
    src/projectbrief.cpp \
    src/projectfiletools.cpp \
    src/projecttreedock.cpp \
    src/projecttreemodel.cpp \
    src/usagestatswidget.cpp \
    src/projectworkspace.cpp \
    src/projectcontext.cpp \
    src/qwencloudclient.cpp \
    src/secretbox.cpp \
    src/settingspage.cpp \
    src/settingstools.cpp \
    src/speechinput.cpp \
    src/teamschemaeditor.cpp \
    src/toolcatalog.cpp \
    src/toolrunner.cpp \
    src/updatechecker.cpp \
    src/vcsrepo.cpp \
    src/windowchrome.cpp \
    src/worker.cpp \
    src/workergraphwidget.cpp \
    src/workerschema.cpp \
    src/workermanager.cpp \
    src/workertools.cpp \
    src/ptyprocess.cpp \
    src/runcommandutil.cpp \
    src/terminalscreen.cpp \
    src/shellwindow.cpp \
    third_party/libvterm/src/encoding.c \
    third_party/libvterm/src/keyboard.c \
    third_party/libvterm/src/mouse.c \
    third_party/libvterm/src/parser.c \
    third_party/libvterm/src/pen.c \
    third_party/libvterm/src/screen.c \
    third_party/libvterm/src/state.c \
    third_party/libvterm/src/unicode.c \
    third_party/libvterm/src/vterm.c

RESOURCES += icons.qrc fonts.qrc license.qrc

DISTFILES += LICENSE

# Executable icon (Windows).
win32:RC_ICONS = icon/unique.ico

# plugins/cad/cad.pro builds bin/plugins/cad.dll. Unique loads it from plugins/.
# Qt 5.9 loads OpenSSL 1.0.2 (libeay32.dll / ssleay32.dll) from the executable directory.
# The 64-bit kit uses its own OpenSSL. PDFium in this tree is 32-bit.
win32: LIBS += -lwinmm -lole32 -luuid -luser32 -ldwmapi -ladvapi32

win32 {
    equals(QT_ARCH, x86_64) {
        OPENSSL_DIR = $$PWD/3rdparty/openssl-win64
    } else {
        OPENSSL_DIR = $$PWD/3rdparty/openssl
    }
    # $(DESTDIR) is the make variable. $$DESTDIR is expanded while the .pro
    # is parsed, before -after DESTDIR=... and would bake in bin/.
    QMAKE_POST_LINK += $$escape_expand(\\n\\t) \
        $(COPY_FILE) $$shell_path($$OPENSSL_DIR/libeay32.dll) $(DESTDIR)
    QMAKE_POST_LINK += $$escape_expand(\\n\\t) \
        $(COPY_FILE) $$shell_path($$OPENSSL_DIR/ssleay32.dll) $(DESTDIR)
    !equals(QT_ARCH, x86_64) {
        QMAKE_POST_LINK += $$escape_expand(\\n\\t) \
            $(COPY_FILE) $$shell_path($$PWD/3rdparty/pdfium/bin/pdfium.dll) $(DESTDIR)
    }
    QMAKE_POST_LINK += $$escape_expand(\\n\\t) \
        $$shell_path($$[QT_INSTALL_BINS]/windeployqt) --release --compiler-runtime --no-translations $(DESTDIR_TARGET)
}

#----------------------------------------------
# The default runtime configuration lives in assets/defaults, which git tracks.
# Every build copies it into bin/config, so the strings and themes are never
# edited in place: a change in bin/config is overwritten by the next build.
# The copy is additive — settings.ini and config/ai, which the program creates
# at run time, are left untouched.
CFGSYNC_SRC = $$shell_path($$PWD/assets/defaults)
CFGSYNC_DST = $$shell_path($$PWD/bin/config)

win32 {
    # Runs after every link, together with the DLL copies below.
    QMAKE_POST_LINK += $$escape_expand(\\n\\t) \
        $$shell_quote($$shell_path($$PWD/tools/sync-config.cmd))
} else {
    QMAKE_POST_LINK += $$escape_expand(\\n\\t) \
        sh $$shell_quote($$shell_path($$PWD/tools/sync-config.sh))
}
