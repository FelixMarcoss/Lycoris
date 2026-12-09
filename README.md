# Lycoris: código-fonte (C# / WPF)

Programa para Windows que injeta um mod menu **Dear ImGui + ByNameModding (BNM) + ShadowHook** em jogos Unity IL2CPP
de Android, com explorador do dump IL2CPP. Quem só quer **usar** abre `..\Lycoris\Lycoris.exe`.

## As 2 pastas (dentro de `Projetos`)

| Pasta | O que é |
|---|---|
| `Lycoris_Fonte\` (esta) | O código-fonte C# **e o `template\`** (projeto Android básico do mod menu). |
| `Lycoris\` | O programa **pronto**: `Lycoris.exe` + `template\` + `tools\` + `env\` + `work\` (os jogos). Gerada pelo `Publicar.ps1`. |

## Estrutura desta pasta

| Item | O que é |
|---|---|
| `App.xaml`, `App.xaml.cs` | Início do programa e tratamento de erros. |
| `UI\` | A janela (`MainWindow.xaml` e `.cs`). |
| `Core\` | A lógica (inclui `Downloader` e `TemplateResource`, que baixam as ferramentas e extraem o template embutido): `Injector` (injeção), `NewProject`, `Il2CppDump`, `EnvCheck`, `Workflow` (os passos), `Model` (caminhos, diagnóstico), `ApkText`, `Tools`, `Proc`. |
| `Tests\` | Checagens automáticas (sem jogo e contra um jogo real). |
| `template\` | Projeto Android (ImGui + BNM + ShadowHook). Só o básico para rodar: os mods ficam em `Mods.h` e a interface em `MenuUI.h`; o menu vai numa janela da Activity (`MenuWindow.java`), sem o limite de opacidade do Android. |
| `Lycoris.csproj`, `app.manifest` | Configuração de compilação. |
| `Publicar.ps1` | Compila, troca o `.exe` e o `template\` em `..\Lycoris`, e gera `dist\Lycoris_portatil.zip`. |

## Compilar

Requer o .NET SDK 10 (só para compilar). O pacote `ModernWpfUI 0.9.6` vem do cache NuGet (ou da internet na primeira vez).

```powershell
powershell -File Publicar.ps1           # publica o .exe em ..\Lycoris e gera dist\Lycoris_portatil.zip
dotnet build -c Release                 # só compilar (rodando daqui, usa tools\ de ..\Lycoris)
dotnet run --project Tests -c Release   # checagens isoladas
```

Opções de linha de comando do programa: `--light`, `--dark`, `--page flow|dump|explore|env`, `--baixar` (baixa o que falta sem perguntar).

Para atualizar uma ferramenta baixável (nova versão do apktool, por exemplo), edite a URL, a versão e o SHA-256 em `Core\Downloader.cs`.
O `Publicar.ps1` embute o `template\` desta pasta no `.exe` (como `template.zip`).

## Explorar (Core\Explorer + UI\ExplorePage.cs)

Porte do LegendsExplorer: `ExParser` (dump.cs → tipos/membros; campos com `// 0xNN` e métodos abstratos entram), `Classificador` + `ExRegras`
(regras em JSON: prefixo/sufixo/regex/namespace/base + herança + evidência nos membros), `ExWorkspace` (cache, regras e overrides **por jogo**
em `<jogo>_dump\explorer\`), `ExProfile` (perfil para IA e importação validada de regras) e `ExHook` (hook de log).
`regras.generico.json` (padrão) e `regras.legends.json` (afinado no Legends; usado quando o nome do jogo contém "legends") vão embutidos no .exe.

```powershell
dotnet run --project Tests -c Release -- explorer "C:\...\dump.cs"   # teste isolado do Explorer
```
Opções só para teste da tela: `--nome <jogo> --pasta <base> --shot <prefixo>` (salva PNGs da aba Explorar e sai, sem gravar as configurações).

## Setup automático (Core\EnvSetup.cs, UI\SetupPage.cs)

`EnvSetup.Plan()` compara o PC com o que o template exige e lista o que falta; `EnvSetup.RunAsync()` instala (tools\, env\jdk, env\sdk).
`AppEnv.FindJava/FindSdk` preferem o que já existe no PC (java 17+, SDK completo) e caem no ambiente portátil. O aceite da licença do
Android SDK vem da janela (`licenseAccepted`); sem ele nada do SDK é baixado. Versões e SHA-256 do JDK e das command-line tools estão fixos em `EnvSetup.cs`.

```powershell
dotnet run --project Tests -c Release -- setup      # testes isolados (zip, SDK completo, download com SHA certo/errado; sem baixar GB)
```
Variáveis só para teste: `MMT_ROOT=<pasta>` (raiz do pacote) e `MMT_ISOLATED=1` (ignora o JDK/SDK do PC). Opções da janela: `--sem-setup`, `--setup-shot <png>`.
