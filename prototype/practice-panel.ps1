# Practice panel for the Quantum Conundrum mod: switch locks, pick a level. Talks to the practice copy of the game only.
param([int]$Port=38202,[string]$SelfTest)
Add-Type -AssemblyName System.Windows.Forms,System.Drawing
$cats=[ordered]@{safes='Safes';furniture='Furniture';light='Light Items';birds='Drinking Birds';scales='Weighted Buttons';glass='Breakable Glass';fans='Fans';beams='Blue Beams';pads='Launch Pads';vats='Dodecahedrons and Vats';ids='IDS Power';dollis='DOLLIs';buttons='Buttons';levers='Levers'}
$dims=[ordered]@{Fluffy='Fluffy';Heavy='Heavy';SlowMo='Slow Motion';ReverseGrav='Reverse Gravity'}
$levels=Get-Content (Join-Path $PSScriptRoot 'practice-levels.txt') | ForEach-Object { $p=$_.Split('|'); [pscustomobject]@{Map=$p[0];Title=$p[1];Has=$p[2].Split(' ')} }
$script:net=$null
function Send-Game([string]$line){
  try {
    if(!$script:net){ $c=New-Object Net.Sockets.TcpClient; $r=$c.BeginConnect('127.0.0.1',$Port,$null,$null); if(!$r.AsyncWaitHandle.WaitOne(150) -or !$c.Connected){ $c.Close(); return $null }; $c.ReceiveTimeout=1500; $script:net=$c; $script:rd=New-Object IO.StreamReader($c.GetStream()) }
    $b=[Text.Encoding]::ASCII.GetBytes($line+"`n"); $script:net.GetStream().Write($b,0,$b.Length); $o=@(); while($true){ $l=$script:rd.ReadLine(); if($l -eq $null){ throw 'closed' }; if($l -eq '.'){ break }; $o+=$l }; return ,$o
  } catch { if($script:net){ $script:net.Close() }; $script:net=$null; return $null }
}
$f=New-Object Windows.Forms.Form -Property @{Text='Quantum Conundrum practice';ClientSize='560,470';FormBorderStyle='FixedSingle';MaximizeBox=$false;Font=(New-Object Drawing.Font('Segoe UI',9))}
function Add-Control($type,$props){ $x=New-Object "Windows.Forms.$type" -Property $props; $f.Controls.Add($x); $x }
$status=Add-Control Label @{Location='12,10';Size='536,20';Text='Waiting for the game...'}
[void](Add-Control Label @{Location='12,38';Size='200,18';Text='Locked (ticked = locked)'})
$box=@{}; $script:busy=$false; $y=58
foreach($k in @($dims.Keys)+@($cats.Keys)){ $c=Add-Control CheckBox @{Location="16,$y";Size='200,20';Text=$(if($dims.Contains($k)){$dims[$k]+' (dimension)'}else{$cats[$k]});Tag=$k}; $c.Add_CheckedChanged({ if(!$script:busy){ [void](Send-Game "$(if($this.Checked){'lock'}else{'unlock'}) $($this.Tag)") } }); $box[$k]=$c; $y+=21 }
$all=Add-Control Button @{Location='16,424';Size='95,28';Text='Lock all'}; $none=Add-Control Button @{Location='117,424';Size='95,28';Text='Unlock all'}
$all.Add_Click({ foreach($k in $cats.Keys){ $box[$k].Checked=$true } }); $none.Add_Click({ foreach($c in $box.Values){ $c.Checked=$false } })
[void](Add-Control Label @{Location='236,38';Size='120,18';Text='Show levels with'})
$pick=Add-Control ComboBox @{Location='356,35';Size='190,22';DropDownStyle='DropDownList'}; [void]$pick.Items.Add('(anything)'); foreach($n in $cats.Values){ [void]$pick.Items.Add($n) }
$list=Add-Control ListBox @{Location='236,64';Size='310,316';IntegralHeight=$false}
$script:shown=@()
$fill={ $key=if($pick.SelectedIndex -gt 0){ @($cats.Keys)[$pick.SelectedIndex-1] }; $script:shown=@($levels | Where-Object { !$key -or $_.Has -contains $key }); $list.BeginUpdate(); $list.Items.Clear(); foreach($l in $script:shown){ [void]$list.Items.Add($l.Title) }; $list.EndUpdate() }
$pick.Add_SelectedIndexChanged($fill); $pick.SelectedIndex=0
$go=Add-Control Button @{Location='236,388';Size='150,28';Text='Go to this level now'}; $next=Add-Control Button @{Location='396,388';Size='150,28';Text='Put after next hallway'}
$door=Add-Control Button @{Location='236,424';Size='150,28';Text='Open the exit door'}; $script:say=''; $script:sayUntil=Get-Date
function Show-Text($t){ $script:say=$t; $script:sayUntil=(Get-Date).AddSeconds(4); $status.Text=$t }
function Get-Picked { if($list.SelectedIndex -ge 0){ $script:shown[$list.SelectedIndex] } else { Show-Text 'Pick a level in the list first.' } }
$go.Add_Click({ $l=Get-Picked; if($l){ $r=Send-Game "ap go $($l.Map)"; Show-Text $(if($r -eq 'ok'){"Going to $($l.Title)"}else{'That is not possible right now.'}) } }); $list.Add_DoubleClick({ $go.PerformClick() })
$next.Add_Click({ $l=Get-Picked; if($l){ [void](Send-Game "ap next $($l.Map)"); Show-Text "The next hallway leads to $($l.Title)" } })
$door.Add_Click({ $r=Send-Game 'ap door'; Show-Text $(if($r -eq 'ok'){'Exit door opened'}else{"Not possible here: $r"}) })
function Update-Panel {
  $i=Send-Game 'ap info'; $on=$i -and $i.Count -ge 3
  if($on){ $m=$i[0].Substring(5).Trim(); $t=($levels | Where-Object Map -eq $m).Title; $have=$i[2].Split(' '); $script:busy=$true; foreach($k in $box.Keys){ $w=$have -ccontains $k; if($box[$k].Checked -ne $w){ $box[$k].Checked=$w } }; $script:busy=$false; $line=if($t){"You are in $t"}else{'Connected. Pick a level.'} } else { $line='Waiting for the game...' }
  if((Get-Date) -gt $script:sayUntil){ $status.Text=$line }
}
if($SelfTest){ Update-Panel; "status: $($status.Text)"; $list.SelectedIndex=0; $pick.SelectedItem='Dodecahedrons and Vats'; "vat levels: $($script:shown.Title -join ', ')"; $box['fans'].Checked=$true; Update-Panel; "after ticking fans: $((Send-Game 'ap info')[2])"; $none.PerformClick(); foreach($c in $box.Values){ $c.Checked=$false }; "after unticking: $((Send-Game 'ap info')[2])"; $b=New-Object Drawing.Bitmap $f.Width,$f.Height; $G=[Drawing.Graphics]::FromImage($b); $G.Clear($f.BackColor); foreach($c in $f.Controls){ $c.DrawToBitmap($b,$c.Bounds) }; $b.Save($SelfTest); exit } # without opening the window
$timer=New-Object Windows.Forms.Timer -Property @{Interval=700}; $timer.Add_Tick({ Update-Panel }); $timer.Start()
[void]$f.ShowDialog()
