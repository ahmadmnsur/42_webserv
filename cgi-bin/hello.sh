#!/bin/bash
echo "Content-Type: text/html"
echo ""
echo "<html><head><title>Shell CGI Test</title></head><body>"
echo "<h1>Hello from Shell CGI!</h1>"
echo "<p>Current date: $(date)</p>"
echo "<p>Request method: $REQUEST_METHOD</p>"
echo "<p>Script nameaaaaaaaaaaa: $SCRIPT_NAME</p>"
echo "<p>Server name: $SERVER_NAME</p>"
echo "<p>Server port: $SERVER_PORT</p>"
echo "<h2>Environment Variables:</h2>"
echo "<ul>"
env | sort | while IFS='=' read -r name value; do
    echo "<li><strong>$name:</strong> $value</li>"
done
echo "</ul>"
echo "</body></html>"