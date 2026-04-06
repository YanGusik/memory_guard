--TEST--
MemoryGuard::stop() disables monitoring
--EXTENSIONS--
memory_guard
--FILE--
<?php
MemoryGuard::watch('1GB');  // лимит не будет превышен
MemoryGuard::stop();

try {
    MemoryGuard::current();
    echo 'ok';
} catch (MemoryLimitException $e) {
    echo 'fail';
}
?>
--EXPECT--
ok
