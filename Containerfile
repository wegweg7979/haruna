# Builder image for Haruna: a Fedora host provides the Qt/KF6 runtime but not
# the -devel packages, so bin/gui-build compiles in this container.
FROM quay.io/fedora/fedora:45
RUN dnf install -y --setopt=install_weak_deps=False \
    cmake ninja-build gcc-c++ extra-cmake-modules gettext git \
    qt6-qtbase-devel qt6-qtdeclarative-devel qt6-qt5compat-devel \
    qt6-qtshadertools-devel qt6-qtquickcontrols2-devel qt6-qtsvg-devel \
    qt6-qtwayland-devel \
    qt6-qtquickcontrols2 qt6-qtdeclarative \
    kf6-kcolorscheme-devel kf6-kconfig-devel kf6-kcoreaddons-devel \
    kf6-kfilemetadata-devel kf6-ki18n-devel kf6-kiconthemes-devel \
    kf6-kio-devel kf6-kirigami-devel kf6-kwindowsystem-devel \
    kf6-kcrash-devel kf6-kirigami kf6-kcolorscheme kf6-ki18n \
    kf6-kiconthemes kf6-kio kf6-kfilemetadata kf6-kwindowsystem \
    kf6-kcrash kf6-kconfig kf6-kcoreaddons kf6-qqc2-desktop-style \
    kf6-kitemmodels kf6-kitemmodels-devel \
    mpvqt mpvqt-devel mpv-libs mpv \
    kdsingleapplication-qt6 kdsingleapplication-qt6-devel \
    libavcodec-free libavcodec-free-devel libavformat-free-devel \
    libavutil-free-devel libswscale-free-devel libswresample-free-devel \
    breeze-icon-theme fontconfig \
    xorg-x11-server-Xvfb mesa-dri-drivers xcb-util-cursor \
    && dnf clean all
# Haruna's master needs the MpvQt seek signal, which Fedora's 1.1.1 package
# does not ship yet.
RUN git clone --depth 1 https://invent.kde.org/libraries/mpvqt.git /tmp/mpvqt \
    && cmake -S /tmp/mpvqt -B /tmp/mpvqt/build -G Ninja -DCMAKE_BUILD_TYPE=Release -DCMAKE_INSTALL_PREFIX=/usr \
    && cmake --build /tmp/mpvqt/build \
    && cmake --install /tmp/mpvqt/build \
    && rm -rf /tmp/mpvqt
