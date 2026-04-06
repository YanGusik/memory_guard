--TEST--
MemoryGuard::watch() throws ValueError on unknown unit
--EXTENSIONS--
memory_guard
--FILE--
<?php
try {
    MemoryGuard::watch('50XB');
} catch (ValueError $e) {
    echo 'caught';
}
?>
--EXPECT--
caught
