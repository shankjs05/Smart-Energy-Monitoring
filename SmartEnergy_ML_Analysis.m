%% SMART ENERGY MONITORING - MATLAB ML ANALYSIS
clc;
clear;

%% THINGSPEAK CONFIGURATION
channelID = 3392828;
readAPIKey = 'YOUR_READ_API_KEY'; % Configure locally.
numPoints = 500;

%% FETCH DATA FROM THINGSPEAK
disp('Fetching data from ThingSpeak...');
data = thingSpeakRead(channelID, ...
    'ReadKey', readAPIKey, ...
    'NumPoints', numPoints);
disp('Data fetched successfully!');

%% FIELD MAPPING
% Field 1 -> Voltage
% Field 2 -> Current
% Field 3 -> Power
% Field 4 -> Temperature
% Field 5 -> Relay Status
% Field 6 -> Frequency
voltage     = data(:,1);
current     = data(:,2);
power       = data(:,3);
temperature = data(:,4);
relayStatus = data(:,5);   %#ok<NASGU>
frequency   = data(:,6);

%% REMOVE INVALID VALUES
validRows = ~isnan(voltage) & ...
            ~isnan(current) & ...
            ~isnan(power) & ...
            ~isnan(temperature) & ...
            ~isnan(frequency);
voltage     = voltage(validRows);
current     = current(validRows);
power       = power(validRows);
temperature = temperature(validRows);
frequency   = frequency(validRows);

%% CREATE TABLE
T = table(voltage, current, power, frequency, temperature);

%% AUTO LABELING BASED ON FINAL PROJECT CONDITIONS
labels = strings(height(T),1);
for i = 1:height(T)
    if temperature(i) > 40
        labels(i) = "HighTemp";
    elseif voltage(i) < 200 || voltage(i) > 250
        labels(i) = "VoltageFault";
    elseif frequency(i) < 49 || frequency(i) > 51
        labels(i) = "FrequencyFault";
    else
        labels(i) = "Normal";
    end
end
T.Condition = categorical(labels);
disp('Data labeling completed!');

%% DISPLAY SAMPLE DATA
disp('First 10 samples:');
disp(T(1:min(10,height(T)),:));

%% INPUT & OUTPUT
X = T(:,1:5);          % Voltage, Current, Power, Frequency, Temperature
Y = T.Condition;

%% TRAIN / TEST SPLIT
cv = cvpartition(height(T), 'HoldOut', 0.2);
trainIdx = training(cv);
testIdx  = test(cv);
XTrain = X(trainIdx,:);
YTrain = Y(trainIdx);
XTest = X(testIdx,:);
YTest = Y(testIdx);

%% TRAIN ML MODEL
disp('Training Decision Tree...');
model = fitctree(XTrain, YTrain);
disp('Training completed!');

%% MODEL PREDICTION
YPred = predict(model, XTest);

%% ACCURACY
accuracy = sum(YPred == YTest) / numel(YTest) * 100;
fprintf('\nModel Accuracy = %.2f%%\n', accuracy);

%% CONFUSION MATRIX
confMat = confusionmat(YTest, YPred);
disp('Confusion Matrix:');
disp(confMat);

%% FEATURE IMPORTANCE
importance = predictorImportance(model);
disp('Feature Importance:');
featureNames = {'Voltage', 'Current', 'Power', 'Frequency', 'Temperature'};
for i = 1:length(featureNames)
    fprintf('%s = %.4f\n', featureNames{i}, importance(i));
end

%% TEST SAMPLE INPUT
newInput = table(230, ...      % Voltage
                 2.5, ...      % Current
                 500, ...      % Power
                 50.0, ...     % Frequency
                 35, ...       % Temperature
'VariableNames', ...
{'voltage', ...
 'current', ...
 'power', ...
 'frequency', ...
 'temperature'});
prediction = predict(model, newInput);
fprintf('\nPredicted Condition: ');
disp(prediction);

%% SAVE MODEL
save('SmartEnergy_ML_Model.mat', 'model');
disp('Model saved successfully!');
