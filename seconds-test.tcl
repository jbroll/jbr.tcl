#!/usr/bin/env tclsh
#
package require tcltest
namespace import tcltest::*

source [file dirname [file normalize [info script]]]/seconds.tcl

set marker [file join [temporaryDirectory] seconds-marker]
file delete $marker

test seconds-units "units, sums and plain numbers" -body {
    lmap time { 1000 15s 2m 05s 1h 1.5h 7d 1y 1h+30m -0 } { expr { [string index $time 0] eq "-" ? "now" : [milliseconds $time] } }
} -result {1000 15000 120000 5000 3600000 5400000.0 604800000 31536000000 5400000 now}

test seconds-relative "a sign makes the time relative to now" -body {
    expr { abs([clock seconds] - 3600 - [seconds -1h]) <= 1 }
} -result 1

test seconds-text "anything else is an error, not a script" -body {
    set bad [list "\[exec touch $marker\]" "-1h\[exec touch $marker\]" {$::env(HOME)} "1h;2" "" "1x" "1h\n" "(1)"]
    list [lmap time $bad { catch { seconds $time } }] \
         [catch { seconds 1h "\[exec touch $marker\]" }] [file exists $marker]
} -result {{1 1 1 1 1 1 1 1} 1 0}

set failed $::tcltest::numTests(Failed)
cleanupTests
exit [expr { $failed > 0 }]
