--TEST--
MemoryGuard::watch() does not throw when limit is not exceeded
--EXTENSIONS--
memory_guard
--FILE--
<?php
try {
    MemoryGuard::watch('1GB');
    echo 'ok';
} catch (MemoryLimitException $e) {
    echo 'fail';
}
?>
--EXPECT--
ok
