#!/usr/bin/php
<?php
echo "Content-Type: text/html\r\n";
echo "\r\n";
echo "<html><head><title>PHP Environment Info</title></head><body>";
echo "<h1>PHP CGI Environment</h1>";
echo "<h2>Server Variables:</h2>";
echo "<ul>";
foreach($_SERVER as $key => $value) {
    echo "<li><strong>$key:</strong> $value</li>";
}
echo "</ul>";
echo "<h2>Environment Variables:</h2>";
echo "<ul>";
foreach($_ENV as $key => $value) {
    echo "<li><strong>$key:</strong> $value</li>";
}
echo "</ul>";
echo "</body></html>";
?>