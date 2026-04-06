--TEST--
MemoryGuard::watch() throws ValueError on invalid format
--EXTENSIONS--
memory_guard
--FILE--
<?php
try {
    MemoryGuard::watch('abc');
} catch (ValueError $e) {
    echo 'caught';
}
?>
--EXPECT--
caught
