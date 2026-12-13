set auto_path [linsert $auto_path 0 [file join [file dirname [file normalize [info script]]] lib]]
package require Tk
package require TkX

set fails 0
proc check {name ok} {
    global fails
    if {$ok} {puts "PASS: $name"} else {puts "FAIL: $name"; incr fails}
}

set rc [catch {TkX::get_props 0x3e00007} msg opts]
check "get_props on missing window raises" [expr {$rc == 1}]
check "message is 'no such window ...'" [string match "no such window*" $msg]
check "errorcode is TKX BADWINDOW" [expr {[dict get $opts -errorcode] eq "TKX BADWINDOW"}]
puts "still running after BadWindow"

toplevel .t
wm title .t "tkx-test-title"
update
set id [winfo id .t]
set rc [catch {TkX::get_props $id} props]
check "get_props on live window (winfo id) succeeds" [expr {$rc == 0}]
if {$rc == 0} {
    foreach k {role pid command title} {
        check "props has $k" [dict exists $props $k]
    }
    # Without a window manager Tk puts the title on the wrapper window,
    # which is the parent of winfo id and has the id one above it.
    set wrapper [expr {$id + 1}]
    check "title read from wrapper window" \
        [expr {[dict get [TkX::get_props $wrapper] title] eq "tkx-test-title"}]
}

set rc [catch {TkX::list_windows} l]
puts "list_windows: rc=$rc $l"
# With no window manager _NET_CLIENT_LIST is absent and the command has
# always reported that; only an X error exit would be a failure here.
check "list_windows returns" \
    [expr {$rc == 0 || $l eq "failed to get _NET_CLIENT_LIST"}]

exit [expr {$fails ? 1 : 0}]
