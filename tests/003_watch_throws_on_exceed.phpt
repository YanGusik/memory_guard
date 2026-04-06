--TEST--
MemoryGuard throws MemoryLimitException when limit is exceeded
--EXTENSIONS--
memory_guard
--FILE--
<?php
try {
    MemoryGuard::watch('1B');
    MemoryGuard::current();
    echo 'fail';
} catch (MemoryLimitException $e) {
    echo "caught\n";
    echo $e->limitBytes;
}
?>
--EXPECT--
caught
1
