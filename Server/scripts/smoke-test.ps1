# 冒烟测试：按顺序跑一遍所有接口，任何一步失败都会打印原因。
# 用法：npm run smoke     （需要服务已启动）
#      或 powershell -ExecutionPolicy Bypass -File scripts/smoke-test.ps1

$ErrorActionPreference = "Stop"

$base = if ($env:BASE_URL) { $env:BASE_URL } else { "http://127.0.0.1:8080" }
$email = "demo{0}@kitsune.dev" -f (Get-Random -Minimum 10000 -Maximum 99999)
$password = "123456"
$script:failed = 0

function Step($name) {
    Write-Host ""
    Write-Host "== $name ==" -ForegroundColor Cyan
}

function Ok($msg) {
    Write-Host "   [OK] $msg" -ForegroundColor Green
}

function Fail($msg) {
    Write-Host "   [FAIL] $msg" -ForegroundColor Red
    $script:failed++
}

function Invoke-Api {
    param(
        [string]$Method,
        [string]$Path,
        $Body,
        [string]$Token
    )
    $headers = @{}
    if ($Token) { $headers["Authorization"] = "Bearer $Token" }

    $args = @{
        Method      = $Method
        Uri         = "$base$Path"
        Headers     = $headers
        ContentType = "application/json"
    }
    if ($null -ne $Body) {
        $args["Body"] = ($Body | ConvertTo-Json -Compress)
    }

    try {
        return @{ Code = 200; Data = (Invoke-RestMethod @args) }
    }
    catch {
        $code = 0
        if ($_.Exception.Response) {
            $code = [int]$_.Exception.Response.StatusCode
        }
        return @{ Code = $code; Data = $null; Error = $_.Exception.Message }
    }
}

Write-Host "Kitsune Server smoke test -> $base" -ForegroundColor Yellow

Step "0. health"
$r = Invoke-Api -Method GET -Path "/health"
if ($r.Code -eq 200) { Ok "服务在线" } else { Fail "服务不可达，请先 npm start（$($r.Error)）"; exit 1 }

Step "1. register ($email)"
$r = Invoke-Api -Method POST -Path "/auth/register" -Body @{ email = $email; password = $password; display_name = "Demo" }
if ($r.Code -eq 200 -and $r.Data.account_id) { Ok "account_id = $($r.Data.account_id)" } else { Fail "注册失败: $($r.Error)" }
$accountId = $r.Data.account_id

Step "2. register 重复邮箱，应返回 409"
$r = Invoke-Api -Method POST -Path "/auth/register" -Body @{ email = $email; password = $password }
if ($r.Code -eq 409) { Ok "正确拒绝 email_exists" } else { Fail "期望 409，实际 $($r.Code)" }

Step "3. login 错误密码，应返回 401"
$r = Invoke-Api -Method POST -Path "/auth/login" -Body @{ email = $email; password = "wrong-password" }
if ($r.Code -eq 401) { Ok "正确拒绝 bad_credentials" } else { Fail "期望 401，实际 $($r.Code)" }

Step "4. login 正确密码"
$r = Invoke-Api -Method POST -Path "/auth/login" -Body @{ email = $email; password = $password }
if ($r.Code -eq 200 -and $r.Data.access_token) {
    Ok "拿到 access_token / refresh_token"
    $access = $r.Data.access_token
    $refresh = $r.Data.refresh_token
    Ok "display_name = $($r.Data.display_name)"
    Ok "expires_in = $($r.Data.expires_in)s"
}
else {
    Fail "登录失败: $($r.Error)"
    exit 1
}

Step "5. GET /me（带 token）"
$r = Invoke-Api -Method GET -Path "/me" -Token $access
if ($r.Code -eq 200 -and $r.Data.account_id -eq $accountId) { Ok "身份校验通过: $($r.Data.display_name)" } else { Fail "身份校验失败: $($r.Error)" }

Step "6. GET /me（不带 token），应返回 401"
$r = Invoke-Api -Method GET -Path "/me"
if ($r.Code -eq 401) { Ok "正确拒绝 missing_token" } else { Fail "期望 401，实际 $($r.Code)" }

Step "7. refresh 换新 access_token"
$r = Invoke-Api -Method POST -Path "/auth/refresh" -Body @{ refresh_token = $refresh }
if ($r.Code -eq 200 -and $r.Data.access_token) {
    Ok "刷新成功"
    $access2 = $r.Data.access_token
}
else {
    Fail "刷新失败: $($r.Error)"
    $access2 = $null
}

Step "8. 用新 token 调 /me"
if ($access2) {
    $r = Invoke-Api -Method GET -Path "/me" -Token $access2
    if ($r.Code -eq 200) { Ok "新 token 有效" } else { Fail "新 token 无效: $($r.Error)" }
}
else {
    Fail "跳过（上一步没拿到新 token）"
}

Write-Host ""
if ($script:failed -eq 0) {
    Write-Host "全部通过。" -ForegroundColor Green
    exit 0
}
else {
    Write-Host "$($script:failed) 项失败。" -ForegroundColor Red
    exit 1
}
