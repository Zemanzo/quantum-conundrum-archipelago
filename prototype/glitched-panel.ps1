# Glitched test panel for the Quantum Conundrum mod: starts a level with only what a glitched way needs, sees when you make it, and goes on to the next one.
# The list of ways comes from logic_table.csv (python apworld/tools/make_table.py). Results are kept in apworld/glitched_results.csv.
param([int]$Port=38202,[string]$SelfTest,[string]$Results=(Join-Path $PSScriptRoot '..\apworld\glitched_results.csv'))
Add-Type -AssemblyName System.Windows.Forms,System.Drawing
$names=@{safes='Safes';furniture='Furniture';light='Light Items';birds='Drinking Birds';scales='Weighted Buttons';glass='Breakable Glass';fans='Fans';beams='Blue Beams';pads='Launch Pads';vats='Dodecahedrons and Vats';ids='IDS Power';dollis='DOLLIs';buttons='Buttons';levers='Levers';Fluffy='Fluffy';Heavy='Heavy';SlowMo='Slow Motion';ReverseGrav='Reverse Gravity'}
$words=@{SlowMo='slow';ReverseGrav='reverse';scales='weighted'} # the words of logic_table.csv, where they differ
$marks=@{works='[OK]  ';fails='[NO]  ';skipped='[...]  '}
$tests=@(Get-Content (Join-Path $PSScriptRoot 'glitched-tests.txt') | Where-Object { $_ } | ForEach-Object { $p=$_.Split('|'); $needs=if($p[3] -eq '-'){@()}else{$p[3].Split(' ')}
  [pscustomobject]@{Map=$p[0];Title=$p[1];Kind=$p[2];Needs=$needs;Way=$(if($needs.Count){ ($needs | ForEach-Object { if($words[$_]){$words[$_]}else{$_.ToLower()} }) -join ' + ' }else{'none'});Hard=$p[4] -eq 'hard';Found=$p[5];Result='';Remark='';Date=''} })
if(Test-Path $Results){ foreach($r in Import-Csv $Results){ foreach($t in $tests){ if($t.Map -eq $r.map -and $t.Kind -eq $r.check -and $t.Way -eq $r.way){ $t.Result=$r.result; $t.Remark=$r.remark; $t.Date=$r.date } } } }
$script:old=@(if(Test-Path $Results){ Import-Csv $Results | Where-Object { $r=$_; !($tests | Where-Object { $_.Map -eq $r.map -and $_.Kind -eq $r.check -and $_.Way -eq $r.way }) } }) # ways that are no longer in the table: keep them
function Save-Results { $rows=@($tests | Where-Object { $_.Result -or $_.Remark } | ForEach-Object { [pscustomobject]@{level=$_.Title;map=$_.Map;check=$_.Kind;way=$_.Way;result=$_.Result;remark=$_.Remark;date=$_.Date} })+$script:old; if($rows.Count){ $tmp="$Results.new"; $rows | Export-Csv $tmp -NoTypeInformation -Encoding UTF8; Move-Item $tmp $Results -Force } }
$script:net=$null
function Send-Game([string]$line){
  try {
    if(!$script:net){ $c=New-Object Net.Sockets.TcpClient; $r=$c.BeginConnect('127.0.0.1',$Port,$null,$null); if(!$r.AsyncWaitHandle.WaitOne(150) -or !$c.Connected){ $c.Close(); return $null }; $c.ReceiveTimeout=2500; $script:net=$c; $script:rd=New-Object IO.StreamReader($c.GetStream()) }
    $b=[Text.Encoding]::ASCII.GetBytes($line+"`n"); $script:net.GetStream().Write($b,0,$b.Length); $o=@(); while($true){ $l=$script:rd.ReadLine(); if($l -eq $null){ throw 'closed' }; if($l -eq '.'){ break }; $o+=$l }; return ,$o
  } catch { if($script:net){ $script:net.Close() }; $script:net=$null; return $null }
}
function Get-NeedText($t){ if($t.Needs.Count){ ($t.Needs | ForEach-Object { $names[$_] }) -join ', ' } else { 'nothing at all' } }
$f=New-Object Windows.Forms.Form -Property @{Text='Quantum Conundrum glitched test';ClientSize='620,560';FormBorderStyle='FixedSingle';MaximizeBox=$false;Font=(New-Object Drawing.Font('Segoe UI',9))}
function Add-Control($type,$props){ $x=New-Object "Windows.Forms.$type" -Property $props; $f.Controls.Add($x); $x }
$status=Add-Control Label @{Location='12,10';Size='596,20';Text='Waiting for the game...'}
$now=Add-Control Label @{Location='12,34';Size='596,58';BorderStyle='FixedSingle';Padding='6,4,6,4';Text='No test is running. Pick one and press Start, or press Start to begin with the first one that is left.'}
$list=Add-Control ListBox @{Location='12,102';Size='596,300';IntegralHeight=$false;HorizontalScrollbar=$true}
$needs=Add-Control Label @{Location='12,408';Size='596,34'}
[void](Add-Control Label @{Location='12,450';Size='60,20';Text='Remark'}); $remark=Add-Control TextBox @{Location='74,447';Size='534,23'}
$start=Add-Control Button @{Location='12,480';Size='140,30';Text='Start / again (F3)'}; $ok=Add-Control Button @{Location='164,480';Size='140,30';Text='It works'}
$no=Add-Control Button @{Location='316,480';Size='140,30';Text="Can't be done"}; $skip=Add-Control Button @{Location='468,480';Size='140,30';Text='Skip for now (F4)'}
$auto=Add-Control CheckBox @{Location='14,520';Size='330,24';Text='Go to the next one by itself when it works';Checked=$true}; $left=Add-Control Label @{Location='350,523';Size='258,20';TextAlign='TopRight'}
$script:run=-1; $script:nextAt=$null; $script:retryAt=$null; $script:ready=$false; $script:said=''; $script:sayUntil=Get-Date; $script:busy=$false
function Show-Text($t){ $script:said=$t; $script:sayUntil=(Get-Date).AddSeconds(5); $status.Text=$t }
function Get-Line($i){ $t=$tests[$i]; "$(if($i -eq $script:run){'>> '})$($marks[$t.Result])$($t.Title) - $($t.Kind)$(if($t.Hard){' (very hard)'}): $(if($t.Needs.Count){$t.Way}else{'nothing'})" }
function Update-List { $at=$list.SelectedIndex; $script:busy=$true; $list.BeginUpdate(); if($list.Items.Count -ne $tests.Count){ $list.Items.Clear(); for($i=0;$i -lt $tests.Count;$i++){ [void]$list.Items.Add('') } }; for($i=0;$i -lt $tests.Count;$i++){ $s=Get-Line $i; if($list.Items[$i] -cne $s){ $list.Items[$i]=$s } }; $list.EndUpdate(); if($at -ge 0){ $list.SelectedIndex=$at }; $script:busy=$false
  $w=@($tests | Where-Object Result -eq 'works').Count; $n=@($tests | Where-Object Result -eq 'fails').Count; $left.Text="$w work, $n don't, $($tests.Count-$w-$n) to go" }
function Get-Next([int]$from){ foreach($want in '','skipped'){ for($k=1;$k -le $tests.Count;$k++){ $i=($from+$k)%$tests.Count; if($tests[$i].Result -eq $want -and $i -ne $from){ return $i } } }; -1 } # first what was never tried, then what was skipped
function Start-Test([int]$i){ $t=$tests[$i]; $script:nextAt=$null; $h=if($t.Needs.Count){$t.Needs -join ','}else{'-'}; $r=Send-Game "ap test $($t.Map) $h"
  if($r -ne 'ok'){ $script:retryAt=if($r){ (Get-Date).AddSeconds(2) }else{ $null }; $script:want=$i; Show-Text $(if($r){'The game is busy, trying again in a moment...'}else{'The game is not running yet.'}); return }
  $script:retryAt=$null; $script:from=(Get-Date).AddSeconds(2); $script:run=$i; $script:ready=$false; $goal=if($t.Kind -eq 'finish'){'Finish the level'}else{'Get the collectible'}; $now.Text="$goal`: $($t.Title)$(if($t.Hard){' (very hard)'})`nYou have: $(Get-NeedText $t)"
  $script:tell="ap say `"$goal. You have: $(Get-NeedText $t)`""; $list.SelectedIndex=$i; Update-List; Show-Text "Starting $($t.Title)" }
function Set-Result([string]$r){ $i=if($script:run -ge 0){$script:run}else{$list.SelectedIndex}; if($i -lt 0){ Show-Text 'Pick a test in the list first.'; return }; $t=$tests[$i]; $t.Result=$r; $t.Date=(Get-Date).ToString('yyyy-MM-dd'); Save-Results; $n=Get-Next $i; Update-List
  if($n -lt 0){ $script:run=-1; $now.Text='All done!'; Update-List; [void](Send-Game 'ap say "That was the last one!"'); return }
  if($r -eq 'works' -and !$auto.Checked){ $list.SelectedIndex=$n; $script:run=-1; $now.Text="$($t.Title): it works! Press Start for the next one."; Update-List; return }
  if($r -eq 'works'){ [void](Send-Game "ap say `"It works! Next: $($tests[$n].Title)`""); $script:want=$n; $script:run=-1; $now.Text="$($t.Title): it works!`nNext: $($tests[$n].Title)"; Update-List; $script:nextAt=(Get-Date).AddSeconds(4) } else { Start-Test $n } }
$start.Add_Click({ $i=if($list.SelectedIndex -ge 0){$list.SelectedIndex}else{Get-Next -1}; if($i -ge 0){ Start-Test $i } }); $list.Add_DoubleClick({ $start.PerformClick() })
function Set-Picked([string]$r){ if($list.SelectedIndex -ge 0 -and $list.SelectedIndex -ne $script:run){ $t=$tests[$list.SelectedIndex]; $t.Result=$r; $t.Date=(Get-Date).ToString('yyyy-MM-dd'); Save-Results; Update-List; Show-Text "Saved for $($t.Title)" } else { Set-Result $r } } # another one in the list than the one you play: only write it down
$ok.Add_Click({ Set-Picked 'works' }); $no.Add_Click({ Set-Picked 'fails' }); $skip.Add_Click({ Set-Picked 'skipped' })
$list.Add_SelectedIndexChanged({ if(!$script:busy -and $list.SelectedIndex -ge 0){ $t=$tests[$list.SelectedIndex]; $needs.Text="Needs: $(Get-NeedText $t)"; $script:busy=$true; $remark.Text=$t.Remark; $script:busy=$false } })
$remark.Add_TextChanged({ if(!$script:busy -and $list.SelectedIndex -ge 0){ $tests[$list.SelectedIndex].Remark=$remark.Text } }); $remark.Add_Leave({ Save-Results }); $f.Add_FormClosing({ Save-Results })
function Update-Panel {
  $i=Send-Game 'ap info'; $on=$i -and $i.Count -ge 3; $line='Waiting for the game...'
  if($on){ $m=$i[0].Substring(5).Trim(); $line=if($m){"You are in $(($tests | Where-Object Map -eq $m | Select-Object -First 1).Title)"}else{'Connected.'}
    $k="$(Send-Game 'ap keys')"
    if($k.Contains('3') -and $script:run -ge 0){ Start-Test $script:run } elseif($k.Contains('4') -and $script:run -ge 0){ Set-Result 'skipped' }
    elseif(($script:nextAt -and (Get-Date) -ge $script:nextAt) -or ($script:retryAt -and (Get-Date) -ge $script:retryAt)){ Start-Test $script:want }
    elseif($script:run -ge 0){ $t=$tests[$script:run]; $p=Send-Game 'ap poll'; $hit=@($p | Where-Object { if($t.Kind -eq 'finish'){ $_ -like "done $($t.Map) *" } else { $_ -eq "found $($t.Found)" } }).Count -gt 0
      if($p -and !$hit -and $m -eq $t.Map -and !$script:ready -and (Get-Date) -gt $script:from){ $script:ready=$true; [void](Send-Game $script:tell) } # the old results are gone and the level is there: from now on it counts
      if($hit -and $script:ready){ Set-Result 'works' } } }
  if((Get-Date) -gt $script:sayUntil){ $status.Text=$line }
}
Update-List
if($SelfTest){ $list.SelectedIndex=0; Update-Panel; . $SelfTest; exit } # for tests: runs a script instead of opening the window
$timer=New-Object Windows.Forms.Timer -Property @{Interval=700}; $timer.Add_Tick({ Update-Panel }); $timer.Start()
[void]$f.ShowDialog()
