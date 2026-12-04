param([Parameter(Mandatory=$true)][string]$GuestAddress,
      [Parameter(Mandatory=$true)][string]$FlycastLog,
      [Parameter(Mandatory=$true)][string]$Output,
      [int]$ProcessId=0)
$ErrorActionPreference='Stop'
Add-Type @'
using System;
using System.Runtime.InteropServices;
public class IgnMemory {
 [DllImport("kernel32.dll")] public static extern IntPtr OpenProcess(uint access,bool inherit,int pid);
 [DllImport("kernel32.dll")] public static extern bool ReadProcessMemory(IntPtr process,IntPtr address,byte[] data,int size,out IntPtr read);
 [DllImport("kernel32.dll")] public static extern bool CloseHandle(IntPtr h);
}
'@
$p=if ($ProcessId) { Get-Process -Id $ProcessId } else { Get-Process flycast }
if (@($p).Count -ne 1) { throw 'Multiple Flycast processes found; specify -ProcessId for the tested instance' }
$matchesRam=[regex]::Matches([IO.File]::ReadAllText($FlycastLog),'RAM\(16 MB\) ([0-9a-fA-F]+)')
if (!$matchesRam.Count) { throw 'No 16 MB RAM base found in Flycast log' }
[long]$ram=[Convert]::ToInt64($matchesRam[$matchesRam.Count-1].Groups[1].Value,16)
[long]$offset=[Convert]::ToInt64($GuestAddress,16) -band 0xffffff
$h=[IgnMemory]::OpenProcess(0x410,$false,$p.Id)
if ($h -eq [IntPtr]::Zero) { throw 'OpenProcess failed' }
try {
 $b=New-Object byte[] 65540
 $n=[IntPtr]::Zero
 if (![IgnMemory]::ReadProcessMemory($h,[IntPtr]($ram+$offset),$b,$b.Length,[ref]$n)) { throw 'ReadProcessMemory failed' }
 $count=[Math]::Min([BitConverter]::ToUInt32($b,0),65535)
 $s=[Text.Encoding]::UTF8.GetString($b,4,$count)
 [IO.File]::WriteAllText($Output,$s)
 Write-Output $s
} finally { [IgnMemory]::CloseHandle($h) | Out-Null }
