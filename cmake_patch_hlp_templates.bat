cd %1
call update-htm-templates.bat "..\..\CHANGELOG.md" "PATCH HERE PLEASE" "changelog-template.htm" "changelog.htm"
call update-htm-templates.bat "..\..\LICENSE.md" "PATCH HERE FIRST"
call update-htm-templates.bat "..\..\Source\drivers\asm\LICENSE.md" "PATCH HERE SECOND" "license-temp.htm" "license.htm"
del "license-temp.htm"