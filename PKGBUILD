# Maintainer: TheBuddy59 TheSilvie59@gmail.com
pkgname=crmenu
_reponame=c-radial-menu
pkgver=0.5.1
pkgrel=1
pkgdesc="A radial menu for Wayland/Hyprland written in C++/Qt"
arch=('x86_64')
url="https://github.com/TheBuddy59/c-radial-menu"
license=('GPL3') # Verify actual license in repo
depends=('qt6-base' 'qt6-wayland')
makedepends=('cmake' 'ninja' 'gcc')
source=("${pkgname}-${pkgver}.tar.gz::${url}/archive/refs/tags/v0.5.1.zip")
sha256sums=('SKIP') # Replace with actual sha256sum

build() {
    cd "${srcdir}/${_reponame}-${pkgver}"

    cmake -B build -G Ninja \
        -DCMAKE_BUILD_TYPE=Release \
        -DCMAKE_INSTALL_PREFIX=/usr
    cmake --build build
}

package() {
    cd "${srcdir}/${_reponame}-${pkgver}"

    DESTDIR="${pkgdir}" cmake --install build
    
     install -Dm755 "build/${pkgname}" "${pkgdir}/usr/bin/${pkgname}"
}

