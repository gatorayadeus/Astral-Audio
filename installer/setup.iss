; Instalador de Astral Audio (VST3): BACKVERB, STUTTERVOX, CHOIRDROP, VO-MIX, TOLO y ECLIPSE
[Setup]
AppId={{B7C1F2A4-5D3E-4A7B-9C21-6E0F8A1D3C55}
AppName=Astral Audio Plugins
AppVersion=1.0.0
AppPublisher=Astral Audio
DefaultDirName={commoncf64}\VST3
DisableProgramGroupPage=yes
DirExistsWarning=no
UsePreviousAppDir=no
PrivilegesRequired=admin
ArchitecturesAllowed=x64compatible
ArchitecturesInstallIn64BitMode=x64compatible
OutputDir=Output
OutputBaseFilename=Instalador_Astral_Audio
Compression=lzma2
SolidCompression=yes
WizardStyle=modern
WizardSizePercent=140,140
WizardImageFile=..\previews\banner.bmp
WizardSmallImageFile=..\previews\icon.bmp
UninstallDisplayName=Astral Audio Plugins (VST3)

[Languages]
Name: "spanish"; MessagesFile: "compiler:Languages\Spanish.isl"

[Messages]
WelcomeLabel1=Bienvenido a Astral Audio
WelcomeLabel2=Este asistente instalara tus plugins VST3 en la carpeta de plugins de Windows.%n%nEn la siguiente pantalla podras elegir cuales instalar y ver la interfaz de cada uno.

[Types]
Name: "full"; Description: "Instalacion completa (los 6 plugins)"
Name: "custom"; Description: "Personalizada"; Flags: iscustom

[Components]
Name: "backverb";   Description: "BACKVERB - Reverb invertida";                  Types: full custom
Name: "stuttervox"; Description: "STUTTERVOX - Tartamudeo para voces";           Types: full custom
Name: "choirdrop";  Description: "CHOIRDROP - Generador de coro y estadio";      Types: full custom
Name: "vomix";      Description: "VO-MIX - Asistente de cadena vocal";           Types: full custom
Name: "tolo";       Description: "TOLO - Tololoche (instrumento)";               Types: full custom
Name: "eclipse";    Description: "ECLIPSE - Cinta y vinilo lo-fi";               Types: full custom

[Files]
Source: "..\build\BackVerb_artefacts\Release\VST3\BACKVERB.vst3\*";     DestDir: "{app}\BACKVERB.vst3";   Components: backverb;   Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\build\StutterVox_artefacts\Release\VST3\STUTTERVOX.vst3\*"; DestDir: "{app}\STUTTERVOX.vst3"; Components: stuttervox; Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\build\ChoirDrop_artefacts\Release\VST3\CHOIRDROP.vst3\*";   DestDir: "{app}\CHOIRDROP.vst3";  Components: choirdrop;  Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\build\VoMix_artefacts\Release\VST3\VO-MIX.vst3\*";          DestDir: "{app}\VO-MIX.vst3";     Components: vomix;      Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\build\Tolo_artefacts\Release\VST3\TOLO.vst3\*";             DestDir: "{app}\TOLO.vst3";       Components: tolo;       Flags: ignoreversion recursesubdirs createallsubdirs
Source: "..\build\Eclipse_artefacts\Release\VST3\ECLIPSE.vst3\*";       DestDir: "{app}\ECLIPSE.vst3";    Components: eclipse;    Flags: ignoreversion recursesubdirs createallsubdirs

; Imagenes de vista previa (solo se usan durante la instalacion)
Source: "..\previews\*.bmp"; DestDir: "{tmp}"; Flags: dontcopy

[Code]
var
  PreviewImg: TBitmapImage;

function PreviewFileForIndex(Index: Integer): String;
begin
  case Index of
    0: Result := 'BACKVERB.bmp';
    1: Result := 'STUTTERVOX.bmp';
    2: Result := 'CHOIRDROP.bmp';
    3: Result := 'VOMIX.bmp';
    4: Result := 'TOLO.bmp';
    5: Result := 'ECLIPSE.bmp';
  else
    Result := 'BACKVERB.bmp';
  end;
end;

procedure ShowPreview(Index: Integer);
var
  F: String;
begin
  F := PreviewFileForIndex(Index);
  ExtractTemporaryFile(F);
  PreviewImg.Bitmap.LoadFromFile(ExpandConstant('{tmp}\' + F));
end;

procedure ComponentsListClick(Sender: TObject);
begin
  if WizardForm.ComponentsList.ItemIndex >= 0 then
    ShowPreview(WizardForm.ComponentsList.ItemIndex);
end;

procedure InitializeWizard;
var
  Total, PW, PH: Integer;
begin
  Total := WizardForm.ComponentsList.Width;
  PH := WizardForm.ComponentsList.Height;
  PW := PH * 840 div 528;
  if PW > Total * 62 div 100 then
  begin
    PW := Total * 62 div 100;
    PH := PW * 528 div 840;
  end;

  WizardForm.ComponentsList.Width := Total - PW - ScaleX(10);

  PreviewImg := TBitmapImage.Create(WizardForm);
  PreviewImg.Parent := WizardForm.SelectComponentsPage;
  PreviewImg.Left := WizardForm.ComponentsList.Left + WizardForm.ComponentsList.Width + ScaleX(10);
  PreviewImg.Top := WizardForm.ComponentsList.Top;
  PreviewImg.Width := PW;
  PreviewImg.Height := PH;
  PreviewImg.Stretch := True;
  ShowPreview(0);

  WizardForm.ComponentsList.OnClick := @ComponentsListClick;
  WizardForm.ComponentsList.OnClickCheck := @ComponentsListClick;
end;
