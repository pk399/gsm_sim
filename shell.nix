with (import <nixpkgs> {});
mkShell {
  buildInputs = [
    gcc
    gnumake

    autoconf
    automake
    libtool
    talloc
    gnutls
    libmnl
    lksctp-tools
    pkg-config

    (python3.withPackages (python-pkgs: with python-pkgs; [
      numpy
      matplotlib
      tqdm
    ]))
  ];
}

