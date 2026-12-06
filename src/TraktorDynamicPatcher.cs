using System;
using System.IO;
using System.IO.Compression;
using System.Text;
using System.Linq;
using System.Reflection;
using System.Runtime.InteropServices;
using System.Threading;
using System.Security.Cryptography;
using System.Diagnostics;
using System.ComponentModel;
using System.Windows.Forms;
using System.Drawing;

#if DEDICATED_SCALING
[assembly: AssemblyTitle("Traktor Windows Scaling Fix")]
[assembly: AssemblyVersion("1.0.1.0")]
[assembly: AssemblyFileVersion("1.0.1.0")]
[assembly: AssemblyInformationalVersion("1.0.1")]
#else
[assembly: AssemblyTitle("Traktor Extensions Patcher")]
[assembly: AssemblyVersion("0.5.2.0")]
[assembly: AssemblyFileVersion("0.5.2.0")]
[assembly: AssemblyInformationalVersion("0.5.2")]

#endif

public sealed class PatchRegion {public long Offset;public byte[] Before,After;}
public sealed class PatchPayload {
 public long OriginalLength,PatchedLength;public string OriginalHash,PatchedHash,DllHash;public PatchRegion[] Regions;public byte[] Dll;
 public static string Hex(byte[] b){return BitConverter.ToString(b).Replace("-","").ToLowerInvariant();}
 public static PatchPayload Load(){var p=new PatchPayload();var assembly=Assembly.GetExecutingAssembly();
  using(var input=assembly.GetManifestResourceStream("patch"))using(var zip=new GZipStream(input,CompressionMode.Decompress))using(var r=new BinaryReader(zip)){
   if(Encoding.ASCII.GetString(r.ReadBytes(8))!="TDYMAIN1")throw new Exception("Invalid patch payload.");
   p.OriginalLength=r.ReadInt64();p.PatchedLength=r.ReadInt64();p.OriginalHash=Hex(r.ReadBytes(32));p.PatchedHash=Hex(r.ReadBytes(32));p.DllHash=Hex(r.ReadBytes(32));
   int count=r.ReadInt32();if(count<1||count>100)throw new Exception("Invalid patch-region count.");p.Regions=new PatchRegion[count];
   for(int i=0;i<count;i++){long at=r.ReadInt64();int oldSize=r.ReadInt32(),newSize=r.ReadInt32();if(at<0||oldSize<0||newSize<0||oldSize>4000000||newSize>4000000)throw new Exception("Invalid patch region.");
    byte[] old=r.ReadBytes(oldSize),next=r.ReadBytes(newSize);if(old.Length!=oldSize||next.Length!=newSize)throw new Exception("Incomplete patch payload.");p.Regions[i]=new PatchRegion{Offset=at,Before=old,After=next};}
  }
  using(var input=assembly.GetManifestResourceStream("extension"))using(var output=new MemoryStream()){input.CopyTo(output);p.Dll=output.ToArray();}
  using(var sha=SHA256.Create())if(Hex(sha.ComputeHash(p.Dll))!=p.DllHash)throw new Exception("Embedded extension failed verification.");return p;
 }
}
public sealed class PatchStatus {public bool Patched,Supported,UpdateAvailable;public string Message;}
public static class PatcherCore {
 public const string ExeName="Traktor Pro 4.exe";
#if DEDICATED_SCALING
 public const string DllName="TraktorWinUiScaling.dll",BackupName="Traktor Pro 4.exe.scaling-original";
 const string ReleaseName="Traktor Windows Scaling Fix v1.0.1";
#else
 public const string DllName="TraktorNativeTokens.dll",BackupName="Traktor Pro 4.exe.dynamic-original";
 const string ReleaseName="Traktor Extensions v0.5.2";
 public const int ScalingFeature=4;
#endif
 public static readonly PatchPayload Payload=PatchPayload.Load();
#if DEDICATED_SCALING
 static bool KnownDll(string hash){return hash==Payload.DllHash||hash=="22125b4b080da6021e92df88f5e5c3de8a2e5d96d6bc525c8e8992df20a77877"||hash=="ae3a42820f1b00b615534aa98d5c9c5cd5eb1ad1ac26ab7863b07e3cd03ea91c";}
#else
 static bool KnownDll(string hash){return hash==Payload.DllHash||hash=="3aec2e369426dc264751abb2a547ef9c269c7e3ccb2d7f3612d1f5dd06c14042"||hash=="c1b8522eb74e19515dda620baff2a8e3d54a943b2f1e129d8a749f5e0c4f4de9"||hash=="3fd3c609e71295fbc59530d19ec8f8261cd972f3574f79fa86d5405c152e601f"||hash=="8d1420eb978edb01c2ab0af3bf6d0d9461ed2c50c3f875af488443e463402403"||hash=="0d074ee45d39a5ed9aba7fb573c2918e04c353b9888585b1efbc46fa0e0a2b5e"||hash=="ec97b6de80f0924c17e152581bffdeb91a089fdd9862c044f35e65589e3ef7db"||hash=="019b3634501bcf1ac29249a98e6cb327646ee897af155c82d7289967670a8253"||hash=="d9e64d6a0c143f56a86a821c23047ba3dc34a0534f73d73515efc8d0dcc65e03"||hash=="99ad7e0d4358d1d6526b78edde222dd60a314e117d2f4e85d8af567718e89cbf"||hash=="306e1f59fe7d0d6bed99535e39b9905873334576b2331a47a765b519178a957a"||hash=="d398a11dae2882db60b284fc994f390be08292fabd7819d13b365894ad303af2"||hash=="860f6e5e360ea7a808689352bf7510356f18d6418d4d56a972c67be452a356d0"||hash=="ecfb4e44c953838a7af5128a87ba998a3e7fa535c1f6b902e17508b71cfc8137"||hash=="8de224c8a7345e164676e99274773f623dff2de416e0572bab09b31ad6e4b3fa"||hash=="892288996ba4adfba7532d0bdcc3e4a8e2a871c4cbfd902a1f4b74458671effa"||hash=="93db7327f735dd4158177984d610be64316253994c975c019f04e4ad9ed29f11"||hash=="1d3154d903babe6a31dd113aed8d4069fe8e4ea54092dcee05e5d1db1941633f"||hash=="cbe5f7b3bd8c1ca1e1c1cac39beabd7a32f5418369be777557b178c2255635d3"||hash=="c8dc1272f02e7deb88678d346cda3f8310586c10345eb7d751f66adb57435ca8"||hash=="8c6be5c9ae6ca39ca6c61268eac2d11edaf2bb6c9978fe81c2c43082cb24fd0b";}
#endif
 public static string Hash(string file){using(var stream=File.Open(file,FileMode.Open,FileAccess.Read,FileShare.Read))using(var sha=SHA256.Create())return PatchPayload.Hex(sha.ComputeHash(stream));}
 public static string Executable(string folder){return Path.Combine(Path.GetFullPath(folder),ExeName);}
 public static PatchStatus Status(string folder){string exe=Executable(folder);if(!File.Exists(exe))return new PatchStatus{Message="Traktor Pro 4.exe was not found in this folder."};
  string hash=Hash(exe);bool original=hash==Payload.OriginalHash,patched=hash==Payload.PatchedHash;
#if DEDICATED_SCALING
  if(hash=="b797fed710bfbfea546f0d339881b0e4c24e1624fd5c40300674c47c25250c56")return new PatchStatus{Message="This installation has the combined Traktor Extensions patch. Remove it with its own patcher before applying Windows Scaling Fix."};
#endif
  if(!original&&!patched)return new PatchStatus{Message="Unsupported executable. This patch requires the exact tested Traktor 4.5.1 build 21."};
  if(original){string version=FileVersionInfo.GetVersionInfo(exe).FileVersion??"";if(!version.StartsWith("4.5.1",StringComparison.Ordinal))return new PatchStatus{Message="Unexpected Traktor version."};
   return new PatchStatus{Supported=true,Patched=false,Message="Original Traktor 4.5.1 build 21 executable verified."};}
  string dll=Path.Combine(folder,DllName);string dllHash=File.Exists(dll)?Hash(dll):null;if(dllHash!=null&&!KnownDll(dllHash))return new PatchStatus{Patched=true,Message="An unrecognized extension DLL was detected."};bool update=dllHash!=Payload.DllHash;return new PatchStatus{Supported=true,Patched=true,UpdateAvailable=update,Message=update?"An earlier patch or missing extension was detected. Click Update patch. Your original executable backup is retained.":ReleaseName+" is installed. Click Remove patch to restore the original executable."};
 }
 static void RequireClosed(string exe){foreach(var p in Process.GetProcessesByName("Traktor Pro 4"))using(p){
   string path;try{path=p.MainModule.FileName;}catch(Exception){throw new Exception("A Traktor process could not be inspected. Close Traktor in every Windows session before patching this installation.");}
   if(String.Equals(Path.GetFullPath(path),Path.GetFullPath(exe),StringComparison.OrdinalIgnoreCase))throw new Exception("This Traktor installation is running. Close it normally in every Windows session, then try again.");}}
 static string Temp(string folder){return Path.Combine(folder,".traktor-dynamic-"+Guid.NewGuid().ToString("N")+".tmp");}
 static void DeleteTemp(string path){if(path!=null&&File.Exists(path))File.Delete(path);}
 static void CheckDll(string folder){string file=Path.Combine(folder,DllName);if(File.Exists(file)&&!KnownDll(Hash(file)))throw new Exception("An unrecognized "+DllName+" already exists. It has been left unchanged.");}
 static void InstallDll(string folder,string rollback=null){string dll=Path.Combine(folder,DllName),temp=Temp(folder);try{File.WriteAllBytes(temp,Payload.Dll);if(Hash(temp)!=Payload.DllHash)throw new Exception("Extension verification failed.");if(File.Exists(dll))File.Replace(temp,dll,rollback);else File.Move(temp,dll);temp=null;}finally{DeleteTemp(temp);}}
 static void BuildExecutable(string input,string output,bool forward){File.Copy(input,output,false);using(var file=new FileStream(output,FileMode.Open,FileAccess.ReadWrite,FileShare.None)){
  foreach(var region in Payload.Regions){byte[] expected=forward?region.Before:region.After;byte[] replacement=forward?region.After:region.Before;
   if(expected.Length>0){file.Position=region.Offset;byte[] found=new byte[expected.Length];int n=0;while(n<found.Length){int got=file.Read(found,n,found.Length-n);if(got==0)break;n+=got;}if(n!=expected.Length||!found.SequenceEqual(expected))throw new Exception("Original bytes do not match the verified patch region.");}
   file.Position=region.Offset;file.Write(replacement,0,replacement.Length);
  }file.SetLength(forward?Payload.PatchedLength:Payload.OriginalLength);file.Flush(true);}
  if(Hash(output)!=(forward?Payload.PatchedHash:Payload.OriginalHash))throw new Exception("The reconstructed executable failed final verification.");
 }
 static string WithInstallationLock(string folder,Func<string> action){
  string id;
  using(var sha=SHA256.Create())id=PatchPayload.Hex(sha.ComputeHash(Encoding.Unicode.GetBytes(Executable(folder).ToUpperInvariant())));
  using(var mutex=new Mutex(false,@"Global\TraktorExtensions-"+id)){
   bool locked;
   try{locked=mutex.WaitOne(0);}catch(AbandonedMutexException){locked=true;}
   if(!locked)throw new Exception("Another patcher is updating this Traktor installation. Try again when it finishes.");
   try{return action();}finally{mutex.ReleaseMutex();}
  }
 }
#if DEDICATED_SCALING
 public static string Apply(string folder){
  return WithInstallationLock(folder,()=>{
   string exe=Executable(folder);
   RequireClosed(exe);
   PatchStatus status=Status(folder);
   if(!status.Supported)throw new Exception(status.Message);
   return ApplyFiles(folder,exe,status);
  });
 }
#else
 public const string FeaturesName="TraktorExtensions.ini";
 [DllImport("kernel32.dll", CharSet=CharSet.Unicode)]
 static extern uint GetPrivateProfileInt(string section,string key,int fallback,string file);
 public static int GetInstalledFeatures(string folder){
  string file=Path.Combine(Path.GetFullPath(folder),FeaturesName);
  return (GetPrivateProfileInt("Features","SmartLists",1,file)!=0?1:0)
       | (GetPrivateProfileInt("Features","AdvancedSearch",0,file)!=0?2:0)
       | (GetPrivateProfileInt("Features","UiScaling",0,file)!=0?ScalingFeature:0);
 }
 public static int GetFeatures(string folder){
  return File.Exists(Path.Combine(folder,FeaturesName))?GetInstalledFeatures(folder):3;
 }
 static void CheckFeaturesFile(string folder){string file=Path.Combine(folder,FeaturesName);if(File.Exists(file)&&!File.ReadAllText(file).StartsWith("; TraktorExtensions v1",StringComparison.Ordinal))throw new Exception("Unrecognized TraktorExtensions.ini. It has been left unchanged.");}
 static void SaveFeatures(string folder,int features,string rollback=null){
  string file=Path.Combine(folder,FeaturesName),temp=Temp(folder);
  try{
   File.WriteAllText(temp,"; TraktorExtensions v1\r\n[Features]\r\nSmartLists="+((features&1)!=0?"1":"0")+"\r\nAdvancedSearch="+((features&2)!=0?"1":"0")+"\r\nUiScaling="+((features&ScalingFeature)!=0?"1":"0")+"\r\n",new UTF8Encoding(false));
   if(File.Exists(file))File.Replace(temp,file,rollback);else File.Move(temp,file);
   temp=null;
  }finally{DeleteTemp(temp);}
 }
 public static string Apply(string folder){return WithInstallationLock(folder,()=>ApplySelected(folder,GetFeatures(folder)));}
 public static string Apply(string folder,int features){return WithInstallationLock(folder,()=>ApplySelected(folder,features));}
 static string ApplySelected(string folder,int features){
  if(features<1||features>7)throw new Exception("Choose at least one feature, or use Remove patch.");
  string exe=Executable(folder);
  RequireClosed(exe);
  CheckFeaturesFile(folder);
  PatchStatus status=Status(folder);
  if(!status.Supported)throw new Exception(status.Message);
  return ApplyFeatures(folder,exe,status,features);
 }
 static string ApplyFeatures(string folder,string exe,PatchStatus status,int features){
  string config=Path.Combine(folder,FeaturesName),rollback=Temp(folder);
  string result;
  SaveFeatures(folder,features,rollback);
  try{
   result=ApplyFiles(folder,exe,status);
  }catch{
   if(File.Exists(rollback))File.Replace(rollback,config,null);
   else File.Delete(config);
   throw;
  }
  DeleteTemp(rollback);
  return result+"\r\n\r\nEnabled: "+String.Join(" + ",new[]{(features&1)!=0?"Dynamic Smart Lists":null,(features&2)!=0?"Advanced Search":null,(features&ScalingFeature)!=0?"Interface Scaling":null}.Where(x=>x!=null));
 }
 public static string SetScaling(string folder,bool enabled){return WithInstallationLock(folder,()=>SetScalingSelected(folder,enabled));}
 static string SetScalingSelected(string folder,bool enabled){
  string exe=Executable(folder);
  RequireClosed(exe);
  CheckFeaturesFile(folder);
  PatchStatus status=Status(folder);
  if(!status.Supported)throw new Exception(status.Message);

  int current=status.Patched?GetInstalledFeatures(folder):0;
  int remaining=current&~ScalingFeature;
  if(enabled)return ApplyFeatures(folder,exe,status,remaining|ScalingFeature);
  if((current&ScalingFeature)==0)return "Interface Scaling is already disabled.";
  if(remaining==0)return RemoveFiles(folder,exe);
  SaveFeatures(folder,remaining);
  return "Interface Scaling is disabled. Your other selected extensions are still enabled.";
 }
#endif
 static string ApplyFiles(string folder,string exe,PatchStatus status){
  CheckDll(folder);
  string dll=Path.Combine(folder,DllName),backup=Path.Combine(folder,BackupName);if(status.Patched){if(!File.Exists(dll)||Hash(dll)!=Payload.DllHash){InstallDll(folder);return "Updated "+ReleaseName+". Start Traktor normally.";}return "The patch is already installed.";}
  if(File.Exists(backup)&&Hash(backup)!=Payload.OriginalHash)throw new Exception("The existing original-executable copy does not match this build. It has been left unchanged.");
  string tempExe=null,oldDll=null,tempBackup=null;bool dllAdded=false,committed=false;
  try{
   tempExe=Temp(folder);BuildExecutable(exe,tempExe,true);
   if(!File.Exists(backup)){tempBackup=Temp(folder);File.Copy(exe,tempBackup,false);if(Hash(tempBackup)!=Payload.OriginalHash)throw new Exception("Original-executable copy verification failed.");File.Move(tempBackup,backup);tempBackup=null;}
   if(!File.Exists(dll)){InstallDll(folder);dllAdded=true;}
   else if(Hash(dll)!=Payload.DllHash){oldDll=Temp(folder);InstallDll(folder,oldDll);}
   File.Replace(tempExe,exe,null);tempExe=null;committed=true;
   return "Installed. Launch Traktor using your usual shortcut. Your normal root folder, collection and settings are used.\r\n\r\nOriginal executable saved as:\r\n"+backup;
  }finally{
   if(!committed&&oldDll!=null&&File.Exists(oldDll))File.Replace(oldDll,dll,null);
   if(!committed&&dllAdded&&File.Exists(dll)&&Hash(dll)==Payload.DllHash)File.Delete(dll);
   DeleteTemp(tempExe);DeleteTemp(oldDll);DeleteTemp(tempBackup);
  }
 }
 public static string Remove(string folder){return WithInstallationLock(folder,()=>RemoveSelected(folder));}
 static string RemoveSelected(string folder){string exe=Executable(folder);RequireClosed(exe);PatchStatus status=Status(folder);if(!status.Supported)throw new Exception(status.Message);CheckDll(folder);
  if(!status.Patched)return "The executable is already original. No changes were made.";
  return RemoveFiles(folder,exe);
 }
 static string RemoveFiles(string folder,string exe){
  string backup=Path.Combine(folder,BackupName),temp=null;
  try{temp=Temp(folder);if(File.Exists(backup)){if(Hash(backup)!=Payload.OriginalHash)throw new Exception("The saved original executable failed verification. No changes were made.");File.Copy(backup,temp,false);}else BuildExecutable(exe,temp,false);
   if(Hash(temp)!=Payload.OriginalHash)throw new Exception("Original executable verification failed.");File.Replace(temp,exe,null);temp=null;
   string dll=Path.Combine(folder,DllName);if(File.Exists(dll))File.Delete(dll);
#if !DEDICATED_SCALING
   string featureFile=Path.Combine(folder,FeaturesName);if(File.Exists(featureFile)&&File.ReadAllText(featureFile).StartsWith("; TraktorExtensions v1",StringComparison.Ordinal))File.Delete(featureFile);
#endif
   return "Removed. The original executable has been restored and our DLL removed.\r\n\r\nYour collection/settings and the saved original-executable copy are retained.";
  }finally{DeleteTemp(temp);}
 }
#if !DEDICATED_SCALING
 public static string SelfTest(string folder,string source){Directory.CreateDirectory(folder);string exe=Executable(folder);if(File.Exists(exe))throw new Exception("Test target must be empty.");File.Copy(source,exe);int count=0;
  Action<bool,string> check=delegate(bool ok,string msg){if(!ok)throw new Exception("SELF-TEST: "+msg);count++;};
  check(Status(folder).Supported&&!Status(folder).Patched,"original detection");
  Apply(folder);check(Status(folder).Patched,"patched detection");check(Hash(exe)==Payload.PatchedHash,"patched EXE hash");check(Hash(Path.Combine(folder,BackupName))==Payload.OriginalHash,"exact original copy");check(Hash(Path.Combine(folder,DllName))==Payload.DllHash,"DLL hash");
  Apply(folder);check(Hash(exe)==Payload.PatchedHash,"repeat apply leaves executable unchanged");
  check(GetFeatures(folder)==3,"both features selected");Apply(folder,1);check(GetFeatures(folder)==1&&Hash(exe)==Payload.PatchedHash,"Smart Lists only selection");Apply(folder,2);check(GetFeatures(folder)==2&&Hash(exe)==Payload.PatchedHash,"Advanced Search only selection");Apply(folder,3);
  for(int mask=4;mask<=7;mask++){Apply(folder,mask);check(GetFeatures(folder)==mask&&Hash(exe)==Payload.PatchedHash,"feature selection "+mask);}Apply(folder,3);
  Remove(folder);check(!File.Exists(Path.Combine(folder,FeaturesName)),"feature configuration removal");check(Hash(exe)==Payload.OriginalHash,"restore from saved original");check(!File.Exists(Path.Combine(folder,DllName)),"DLL removal");
  Apply(folder);File.Delete(Path.Combine(folder,BackupName));Remove(folder);check(Hash(exe)==Payload.OriginalHash,"exact reversal when original copy is missing");
  using(var f=new FileStream(exe,FileMode.Open,FileAccess.ReadWrite)){f.Position=128;int b=f.ReadByte();f.Position=128;f.WriteByte((byte)(b^1));}
  string altered=Hash(exe);bool refused=false;try{Apply(folder);}catch(Exception){refused=true;}check(refused&&Hash(exe)==altered&&!File.Exists(Path.Combine(folder,DllName)),"unsupported executable rejected without mutation");
  using(var f=new FileStream(exe,FileMode.Open,FileAccess.ReadWrite)){f.Position=128;int b=f.ReadByte();f.Position=128;f.WriteByte((byte)(b^1));}
  check(Hash(exe)==Payload.OriginalHash,"test fixture restored");
  Apply(folder);string dll=Path.Combine(folder,DllName);byte[] valid=File.ReadAllBytes(dll),bad=(byte[])valid.Clone();bad[bad.Length-1]^=1;File.WriteAllBytes(dll,bad);refused=false;try{Remove(folder);}catch(Exception){refused=true;}check(refused&&Hash(exe)==Payload.PatchedHash,"unrecognized DLL protected");File.WriteAllBytes(dll,valid);Remove(folder);check(Hash(exe)==Payload.OriginalHash,"final removal");
  return "PASS: "+count+" patcher checks. Apply/remove, repeat apply, original backup, exact reversal, unsupported build and unknown DLL protection.";
 }
#endif
}
#if !DEDICATED_SCALING
public sealed class PatcherWindow:Form {
 TextBox folder=new TextBox();Label status=new Label();Button action=new Button(),browse=new Button(),verify=new Button(),update=new Button();bool remove;CheckBox smart=new CheckBox(),advanced=new CheckBox(),scaling=new CheckBox();
#if SCALING_ONLY
 static readonly bool ScalingOnly=true;
#else
 static readonly bool ScalingOnly=false;
#endif
 int Selection(){return (smart.Checked?1:0)|(advanced.Checked?2:0)|(scaling.Checked?4:0);}
 public PatcherWindow(){Text=ScalingOnly?"Traktor Interface Scaling Patcher v0.5.2":"Traktor Extensions Patcher v0.5.2";ClientSize=new Size(730,ScalingOnly?355:465);FormBorderStyle=FormBorderStyle.FixedDialog;MaximizeBox=false;Font=new Font("Segoe UI",10);StartPosition=FormStartPosition.CenterScreen;
  Controls.Add(new Label{Text=ScalingOnly?"Traktor Interface Scaling v0.5.2":"Traktor Extensions v0.5.2",Font=new Font("Segoe UI",15,FontStyle.Bold),Location=new Point(22,20),AutoSize=true});
  Controls.Add(new Label{Text=ScalingOnly?"Enable or remove Interface Scaling for Traktor 4.5.1 build 21.\r\nExisting Dynamic Smart Lists and Advanced Search selections are preserved.":"Uses your normal collection and settings. Saves a copy of the original executable.\r\nRun this patcher again to update or remove the patch.",Location=new Point(24,65),Size=new Size(680,48)});
  folder.SetBounds(24,128,565,28);folder.Text=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles),"Native Instruments","Traktor Pro 4");Controls.Add(folder);
  browse.Text="Browse\u2026";browse.SetBounds(600,127,105,31);browse.Click+=delegate{using(var d=new FolderBrowserDialog()){d.Description="Select the folder containing Traktor Pro 4.exe";d.SelectedPath=folder.Text;if(d.ShowDialog(this)==DialogResult.OK){folder.Text=d.SelectedPath;Check();}}};Controls.Add(browse);
  status.SetBounds(24,177,680,80);status.Text="Click Check installation to verify the executable and detect the patch.";Controls.Add(status);
  if(!ScalingOnly){
  smart.Text="Dynamic Smart Lists";smart.SetBounds(24,270,260,28);smart.Checked=true;Controls.Add(smart);advanced.Text="Advanced Search (Collection / Beatport)";advanced.SetBounds(292,270,415,28);advanced.Checked=true;Controls.Add(advanced);
  scaling.Text="Interface Scaling";scaling.SetBounds(24,307,681,28);Controls.Add(scaling);
  }
  int buttonY=ScalingOnly?280:385;
  verify.Text="Check installation";verify.SetBounds(24,buttonY,170,38);verify.Click+=delegate{Check();};Controls.Add(verify);
  update.Text="Update patch";update.SetBounds(292,buttonY,170,38);update.Enabled=false;update.Click+=delegate{string selected=folder.Text;int features=Selection();Run(delegate{return ScalingOnly?PatcherCore.SetScaling(selected,true):PatcherCore.Apply(selected,features);},true);};Controls.Add(update);
  action.Text="Apply / Remove";action.SetBounds(505,buttonY,200,38);action.Enabled=false;action.Click+=delegate{string selected=folder.Text;bool removing=remove;int features=Selection();Run(delegate{return ScalingOnly?PatcherCore.SetScaling(selected,!removing):removing?PatcherCore.Remove(selected):PatcherCore.Apply(selected,features);},true);};Controls.Add(action);
  folder.TextChanged+=delegate{action.Enabled=update.Enabled=false;status.Text="Click Check installation to verify this folder.";};Shown+=delegate{Check();};
 }
 void Check(){
  string selected=folder.Text;
  Run(delegate{
   PatchStatus status=PatcherCore.Status(selected);
   if(!status.Supported)return "UNSUPPORTED\n0\n"+status.Message;
   int features=status.Patched?PatcherCore.GetInstalledFeatures(selected):PatcherCore.GetFeatures(selected);
   string kind=status.UpdateAvailable?"UPDATE":status.Patched?"PATCHED":"ORIGINAL";
   string message=status.Message;
   if(ScalingOnly){
    bool enabled=status.Patched&&(features&PatcherCore.ScalingFeature)!=0;
    message=enabled?"Interface Scaling is enabled.":"Interface Scaling is disabled.";
    if(enabled&&status.UpdateAvailable)message+=" An update is available.";
   }
   return kind+"\n"+features+"\n"+message;
  },false);
 }
 void Run(Func<string> work,bool mutation){update.Enabled=action.Enabled=verify.Enabled=browse.Enabled=folder.Enabled=false;status.Text=mutation?"Applying changes and verifying files\u2026":"Checking version and executable hash\u2026";UseWaitCursor=true;var worker=new BackgroundWorker();worker.DoWork+=delegate(object sender,DoWorkEventArgs e){e.Result=work();};worker.RunWorkerCompleted+=delegate(object sender,RunWorkerCompletedEventArgs e){UseWaitCursor=false;verify.Enabled=browse.Enabled=folder.Enabled=true;
   if(e.Error!=null){status.Text=e.Error.Message;action.Enabled=false;MessageBox.Show(this,e.Error.Message,"Traktor patcher",MessageBoxButtons.OK,MessageBoxIcon.Error);return;}
   string result=(string)e.Result;if(mutation){MessageBox.Show(this,result,"Traktor patcher",MessageBoxButtons.OK,MessageBoxIcon.Information);Check();return;}
   string[] fields=result.Split(new[]{'\n'},3);
   string kind=fields[0];
   int features=int.Parse(fields[1]);
   status.Text=fields[2];
   if(ScalingOnly){
    remove=(kind=="PATCHED"||kind=="UPDATE")&&(features&PatcherCore.ScalingFeature)!=0;
    action.Text=remove?"Remove scaling":"Apply scaling";
    update.Text="Update scaling";
    update.Enabled=remove&&kind=="UPDATE";
   }else{
    smart.Checked=(features&1)!=0;
    advanced.Checked=(features&2)!=0;
    scaling.Checked=(features&PatcherCore.ScalingFeature)!=0;
    remove=kind=="PATCHED"||kind=="UPDATE";
    action.Text=remove?"Remove patch":"Apply patch";
    update.Text=kind=="UPDATE"?"Update patch":"Apply selections";
    update.Enabled=kind=="UPDATE"||kind=="PATCHED";
   }
   action.Enabled=kind!="UNSUPPORTED";
  };worker.RunWorkerAsync();}
}
public static class Program {
 [STAThread]public static int Main(string[] args){Application.EnableVisualStyles();Application.SetCompatibleTextRenderingDefault(false);Application.Run(new PatcherWindow());return 0;}
}
#endif
