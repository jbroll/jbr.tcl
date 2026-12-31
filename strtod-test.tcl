#!/usr/bin/env tclsh
package require tcltest
namespace import tcltest::*

source [file join [file dirname [info script]] strtod.tcl]

test strtod-negative-zero {Keep the sign of a zero hour component} -body {
    list [strtod -00:30:00] [strtod -00:00:36] [strtod 00:30:00]
} -result {-0.5 -0.01 0.5}

test strtod-round-trip {Round-trip both signs through sexagesimal} -body {
    lmap x {-5.5 -0.5 0.5 1.25} {strtod [sexagesimal $x]}
} -result {-5.5 -0.5 0.5 1.25}

set failed $::tcltest::numTests(Failed)
cleanupTests
exit [expr {$failed > 0}]
