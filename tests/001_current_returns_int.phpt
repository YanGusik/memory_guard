--TEST--
MemoryGuard::current() returns positive integer
--EXTENSIONS--
memory_guard
--FILE--
<?php
$rss = MemoryGuard::current();
var_dump(is_int($rss) && $rss > 0);
?>
--EXPECT--
bool(true)
