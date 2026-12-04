program control;
var x : integer;
begin
    x := 3;
    while x > 0 do
        x := x - 1;
    if x = 0 then
        writeln(x)
    else
        write(x)
end.
