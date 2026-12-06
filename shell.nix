{ pkgs ? import <nixpkgs> { } }:

let
  nixpkgs-esp-dev-src = builtins.fetchGit {
    url = "https://github.com/mirrexagon/nixpkgs-esp-dev.git";
    ref = "master";
  };

  esp-dev = import nixpkgs-esp-dev-src { };
in
pkgs.mkShell {
  nativeBuildInputs = with pkgs; [
    python3
    esp-dev.esp-idf-xtensa
  ];
  shellHook = ''
    export IDF_PATH="${esp-dev.esp-idf-xtensa}"
    export IDF_TOOLS_PATH="$IDF_PATH/tools"
    export IDF_PYTHON_ENV_PATH="$IDF_PATH/python-env"
    export IDF_PYTHON_CHECK_CONSTRAINTS=no
    export PATH="$IDF_PATH/python-env/bin:$IDF_PATH/tools-bin:$PATH"

    build() {
      idf.py build "$@"
    }
    flash() {
      idf.py flash "$@"
    }
  '';
}
