function print( ... )
	local parts = {}

	for index = 1, select( "#", ... ) do
		parts[index] = tostring( ( select( index, ... ) ) )
	end

	DebugPrint( table.concat( parts, "\t" ) )
end
