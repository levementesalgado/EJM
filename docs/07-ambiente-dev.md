# Ambiente de desenvolvimento (sem root)

Passo a passo usado para deixar backend, frontend e serviço Rust compilando em
uma máquina sem acesso root (Gentoo, GCC 16, Qt 6 do sistema mas **sem Qt 5**).

Tudo é instalado no home do usuário (`~/.local`, `~/Qt5`).

## 1. Ruby 3.4 (compilado)

Rails 7.2 exige Ruby >= 3.1; o projeto usa 3.4.13.

```bash
mkdir -p ~/.local/src ~/.local/rubies && cd ~/.local/src
curl -sSLO https://cache.ruby-lang.org/pub/ruby/3.4/ruby-3.4.13.tar.gz
tar xzf ruby-3.4.13.tar.gz && cd ruby-3.4.13
./configure --prefix="$HOME/.local/rubies/3.4.13" --disable-install-doc --enable-shared
make -j"$(nproc)" && make install
export PATH="$HOME/.local/rubies/3.4.13/bin:$PATH"
ruby -v
```

Dependências de build: `openssl`, `zlib`, `libyaml`, `libffi`, `readline`
(headers de desenvolvimento).

Gems:

```bash
cd ~/repo/EJM/backend
gem install bundler --no-document
bundle config set --local path vendor/bundle
bundle install
```

## 2. Qt 5.15 com Qt Charts (aqtinstall)

O Qt 6 do sistema não tem Qt Charts e o código é Qt 5.

```bash
uv tool install aqtinstall
~/.local/bin/aqt install-qt linux desktop 5.15.2 gcc_64 -m qtcharts --outputdir "$HOME/Qt5"
```

O Qt pré-compilado do aqt depende de GSSAPI/krb5 (bibliotecas da glibc do
Ubuntu). Em distribuições que não trazem `libgssapi_krb5`, extraia os `.deb`:

```bash
mkdir -p ~/.local/ubuntu-libs && cd ~/.local/ubuntu-libs
for n in libgssapi-krb5-2 libkrb5-3 libkrb5support0 libk5crypto3; do
  curl -sSLO "http://archive.ubuntu.com/ubuntu/pool/main/k/krb5/${n}_1.21.3-5ubuntu2_amd64.deb"
done
mkdir -p root && for d in *.deb; do ar x "$d" && tar xf data.tar.* -C /tmp/krb; done
cp -a /tmp/krb/usr/lib/x86_64-linux-gnu/* root/
```

## 3. Frontend

```bash
cd ~/repo/EJM/frontend
cmake -S . -B build -DCMAKE_PREFIX_PATH="$HOME/Qt5/5.15.2/gcc_64" -DCMAKE_BUILD_TYPE=Release
LD_LIBRARY_PATH="$HOME/.local/ubuntu-libs/root" cmake --build build -j"$(nproc)"
```

Para executar:

```bash
LD_LIBRARY_PATH="$HOME/Qt5/5.15.2/gcc_64/lib:$HOME/.local/ubuntu-libs/root" \
  ./build/ejm-frontend
```

A URL da API pode ser trocada por `EJM_API_URL` (padrão
`http://localhost:3000/api/v1`).

## 4. Serviço Rust

Requer `protoc` (não é mais necessário instalar o pacote do sistema — basta o
binário no PATH):

```bash
curl -sSLo /tmp/protoc.zip \
  https://github.com/protocolbuffers/protobuf/releases/download/v25.3/protoc-25.3-linux-x86_64.zip
unzip -q /tmp/protoc.zip -d ~/.local/protoc
ln -sf ~/.local/protoc/bin/protoc ~/.local/bin/protoc

cd ~/repo/EJM/rust-service
cargo build
cargo test
EJM_GRPC_ADDR="[::1]:50051" cargo run
```

## 5. Backend

```bash
cd ~/repo/EJM/backend
bin/rails db:prepare db:seed
bin/rails server -p 3000
```

Verificação rápida da API:

```bash
TOKEN=$(curl -s -X POST http://localhost:3000/api/v1/auth/login \
  -H 'Content-Type: application/json' -d '{"ra":"2024001","senha":"123456"}' \
  | ruby -rjson -e 'puts JSON.parse(STDIN.read)["token"]')
curl -s "http://localhost:3000/api/v1/projetos?search=serra" -H "Authorization: Bearer $TOKEN"
```

## 6. Empacotamento (executável único)

O AppDir embute Qt 5 e um Ruby relocável. Compile o Ruby com
`--enable-load-relative` uma vez (dentro do próprio AppDir):

```bash
cd ~/.local/src/ruby-3.4.13
./configure --prefix="$HOME/repo/EJM/AppDir/ruby" --enable-load-relative \
  --enable-shared --disable-install-doc
make -j"$(nproc)" && make install
```

Compile o serviço Rust em release (usado pelo rastreamento de notícias e pelos
gráficos):

```bash
cd ~/repo/EJM/rust-service && cargo build --release
```

E gere o pacote:

```bash
cd ~/repo/EJM
SELFEXTRACT=1 ./scripts/build-appimage.sh   # EJM-x86_64.run (sem FUSE)
# ou, com appimagetool no PATH:
APPIMAGE=1 ./scripts/build-appimage.sh      # EJM-x86_64.AppImage
```

O primeiro run extrai o runtime em `~/.local/share/ejm/` (ou `$XDG_DATA_HOME`;
para modo portátil use `EJM_DATA_DIR=./ejm-dados ./EJM-x86_64.run`).
O runtime é reextraído automaticamente quando o `.run` é regerado (stamp por
tamanho/mtime), não apenas na primeira execução.

## 7. Documentação (PlantUML)

Os diagramas estão em blocos ```plantuml dentro de `docs/`. Para renderizar
para SVG:

```bash
mkdir -p ~/.local/opt/plantuml
curl -sSLo ~/.local/opt/plantuml/plantuml.jar \
  https://repo1.maven.org/maven2/net/sourceforge/plantuml/plantuml/1.2024.8/plantuml-1.2024.8.jar
./scripts/render-docs.sh    # gera docs/diagramas/*.svg
```

O script usa o comando `plantuml` se existir; senão o `PLANTUML_JAR` ou o jar em
`~/.local/opt/plantuml`. O layout usa o motor interno Smetana, sem Graphviz.

## Observações

- Nada disso exige `sudo`: Ruby compilado, Qt via aqtinstall e `protoc`
  estático ficam no home do usuário.
- `LD_LIBRARY_PATH` só é necessário no link/execução por causa do krb5 do aqt;
  um Qt 5 empacotado pela distribuição dispensa esse passo.
- `scripts/build-appimage.sh` embute Qt 5 e Ruby no AppDir. A glibc e as
  bibliotecas gráficas (X11, OpenGL) continuam vindo do sistema.
- Para gerar o AppImage é preciso o `appimagetool` no PATH; sem ele o script
  monta apenas o AppDir.
