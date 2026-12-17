local function testfn()
	local a = 10
	return a + 20
end

local c = "testConstant"
local b = testfn()
local b = b + 30
return b