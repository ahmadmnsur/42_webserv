#!/usr/bin/php
<?php
echo "Content-Type: text/html\r\n";
echo "\r\n";
echo "<html><head><title>PHP CGI Test</title></head><body>";
echo "<h1>Hello from PHP CGI!</h1>";
echo "<p>Server time: " . date('Y-m-d H:i:s') . "</p>";
echo "<p>Request method: " . $_SERVER['REQUEST_METHOD'] . "</p>";
echo "<p>Script name: " . $_SERVER['SCRIPT_NAME'] . "</p>";
echo "</body></html>";
?>