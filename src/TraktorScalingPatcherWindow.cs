using System;
using System.ComponentModel;
using System.Drawing;
using System.IO;
using System.Windows.Forms;

public sealed class ScalingPatcherWindow : Form {
 readonly TextBox folder=new TextBox();
 readonly Label status=new Label();
 readonly Button browse=new Button(),check=new Button(),apply=new Button(),remove=new Button();

 public ScalingPatcherWindow(){
  Text="Traktor Windows Scaling Fix v1.0.1";
  ClientSize=new Size(730,315);
  FormBorderStyle=FormBorderStyle.FixedDialog;
  MaximizeBox=false;
  Font=new Font("Segoe UI",10);
  StartPosition=FormStartPosition.CenterScreen;

  Controls.Add(new Label{Text="Traktor Windows Scaling Fix",Font=new Font("Segoe UI",15,FontStyle.Bold),Location=new Point(22,20),AutoSize=true});
  Controls.Add(new Label{Text="For Traktor Pro 4.5.1 build 21. Close Traktor before applying or removing the patch.",Location=new Point(24,62),Size=new Size(680,42)});
  folder.SetBounds(24,112,565,28);
  folder.Text=Path.Combine(Environment.GetFolderPath(Environment.SpecialFolder.ProgramFiles),"Native Instruments","Traktor Pro 4");
  Controls.Add(folder);

  browse.Text="Browse\u2026";
  browse.SetBounds(600,111,105,31);
  browse.Click+=delegate{
   using(var dialog=new FolderBrowserDialog()){
    dialog.Description="Select the folder containing Traktor Pro 4.exe";
    dialog.SelectedPath=folder.Text;
    if(dialog.ShowDialog(this)==DialogResult.OK){folder.Text=dialog.SelectedPath;CheckInstallation();}
   }
  };
  Controls.Add(browse);

  status.SetBounds(24,159,680,70);
  Controls.Add(status);

  check.Text="Check installation";check.SetBounds(24,239,170,38);check.Click+=delegate{CheckInstallation();};
  remove.Text="Remove patch";remove.SetBounds(335,239,170,38);remove.Enabled=false;
  apply.Text="Apply patch";apply.SetBounds(535,239,170,38);apply.Enabled=false;
  Controls.AddRange(new Control[]{check,remove,apply});
  apply.Click+=delegate{ChangeInstallation(PatcherCore.Apply);};
  remove.Click+=delegate{ChangeInstallation(PatcherCore.Remove);};
  folder.TextChanged+=delegate{apply.Enabled=remove.Enabled=false;status.Text="Click Check installation to verify this folder.";};
  Shown+=delegate{CheckInstallation();};
 }

 void CheckInstallation(){
  string selected=folder.Text;
  Run(()=>PatcherCore.Status(selected),result=>{
   status.Text=result.Message;
   apply.Text=result.UpdateAvailable?"Update patch":"Apply patch";
   apply.Enabled=result.Supported&&(!result.Patched||result.UpdateAvailable);
   remove.Enabled=result.Supported&&result.Patched;
  });
 }

 void ChangeInstallation(Func<string,string> change){
  string selected=folder.Text;
  Run(()=>change(selected),message=>{
   MessageBox.Show(this,message,Text,MessageBoxButtons.OK,MessageBoxIcon.Information);
   CheckInstallation();
  });
 }

 void Run<T>(Func<T> work,Action<T> complete){
  apply.Enabled=remove.Enabled=check.Enabled=browse.Enabled=folder.Enabled=false;
  status.Text="Checking the Traktor installation\u2026";
  UseWaitCursor=true;
  var worker=new BackgroundWorker();
  worker.DoWork+=delegate(object sender,DoWorkEventArgs args){args.Result=work();};
  worker.RunWorkerCompleted+=delegate(object sender,RunWorkerCompletedEventArgs args){
   worker.Dispose();
   UseWaitCursor=false;
   check.Enabled=browse.Enabled=folder.Enabled=true;
   if(args.Error!=null){
    status.Text=args.Error.Message;
    MessageBox.Show(this,args.Error.Message,Text,MessageBoxButtons.OK,MessageBoxIcon.Error);
   }else complete((T)args.Result);
  };
  worker.RunWorkerAsync();
 }
}

public static class Program {
 [STAThread]
 public static void Main(){
  Application.EnableVisualStyles();
  Application.SetCompatibleTextRenderingDefault(false);
  Application.Run(new ScalingPatcherWindow());
 }
}
