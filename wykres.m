%% STM32 UART logger - temperatura, setpoint, PWM
% Format linii z STM32:
% T=23.45 SP=30.00 duty=42.0

clear;
clc;

% ===== USTAWIENIA =====
port = "COM10";        
baud = 115200;        
czas = 180;            % czas logowania [s]

% ===== SERIAL =====
s = serialport(port, baud);
configureTerminator(s, "CR/LF");
flush(s);

disp("Start logowania...");

% ===== BUFORY =====
t0 = tic;
time = [];
Temp = [];
SP   = [];
Duty = [];

while toc(t0) < czas
    if s.NumBytesAvailable > 0
        line = readline(s);

        % Parsowanie
        tok = regexp(line, ...
            'T=([-+]?\d*\.?\d+)\s+SP=([-+]?\d*\.?\d+)\s+duty=([-+]?\d*\.?\d+)', ...
            'tokens');

        if ~isempty(tok)
            v = str2double(tok{1});
            time(end+1,1) = toc(t0);
            Temp(end+1,1) = v(1);
            SP(end+1,1)   = v(2);
            Duty(end+1,1) = v(3);
        end
    end
end

clear s;
disp("Koniec logowania");

% ===== WYKRESY =====

figure;
plot(time, Temp, 'b'); hold on;
plot(time, SP, 'r--');
grid on;
xlabel('Czas [s]');
ylabel('Temperatura [C]');
legend('T', 'SP');
title('Temperatura i zadana');

figure;
plot(time, Duty, 'k');
grid on;
xlabel('Czas [s]');
ylabel('PWM [%]');
title('Wypelnienie PWM');

figure;
scatter(Duty, Temp, 15, 'filled');
grid on;
xlabel('PWM [%]');
ylabel('Temperatura [C]');
title('Temperatura vs PWM');
