program TestCaseStatement;
var
    num: integer;
begin
    num := 3;

    case num of
        1: writeln('Vous avez choisi un.');
        2: writeln('Vous avez choisi deux.');
        3: writeln('Vous avez choisi trois.');
    else
        writeln('Choix invalide.');
    end;
end.