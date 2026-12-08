#include <algorithm>
#include <cstdio>
#include <fstream>
#include <iomanip>
#include <iostream>
#include <limits>
#include <random>
#include <string>

namespace {

constexpr int kTotalRounds = 10;
constexpr int kFoodPerPerson = 20;
constexpr int kMaxAcresPerPerson = 10;
constexpr double kSeedPerAcre = 0.5;
constexpr double kPlagueChance = 0.15;
constexpr char kSaveFile[] = "hammurabi_save.txt";

struct GameState {
  int round = 1;
  int population = 100;
  int land = 1000;
  double wheat = 2800.0;

  int last_starved = 0;
  int last_arrivals = 0;
  bool last_plague = false;
  int last_harvest = 0;
  int last_yield = 0;
  int last_rats = 0;

  double total_starvation_percent = 0.0;
  int years_played = 0;
};

std::mt19937& RandomEngine() {
  static std::mt19937 engine(std::random_device{}());
  return engine;
}

int RandomInt(int min, int max) {
  std::uniform_int_distribution<int> distribution(min, max);
  return distribution(RandomEngine());
}

bool RandomChance(double probability) {
  std::bernoulli_distribution distribution(probability);
  return distribution(RandomEngine());
}

int ReadNonNegativeInt(const std::string& prompt) {
  while (true) {
    std::cout << prompt;
    int value = 0;
    if (std::cin >> value && value >= 0) {
      return value;
    }

    std::cout << "Введите целое неотрицательное число.\n";
    std::cin.clear();
    std::cin.ignore(std::numeric_limits<std::streamsize>::max(), '\n');
  }
}

bool SaveGame(const GameState& state) {
  std::ofstream file(kSaveFile);
  if (!file) {
    std::cout << "Не удалось сохранить игру.\n";
    return false;
  }

  file << state.round << '\n'
       << state.population << '\n'
       << state.land << '\n'
       << std::setprecision(15) << state.wheat << '\n'
       << state.last_starved << '\n'
       << state.last_arrivals << '\n'
       << state.last_plague << '\n'
       << state.last_harvest << '\n'
       << state.last_yield << '\n'
       << state.last_rats << '\n'
       << state.total_starvation_percent << '\n'
       << state.years_played << '\n';

  return static_cast<bool>(file);
}

bool LoadGame(GameState& state) {
  std::ifstream file(kSaveFile);
  if (!file) {
    return false;
  }

  GameState loaded;
  if (!(file >> loaded.round >> loaded.population >> loaded.land >> loaded.wheat
        >> loaded.last_starved >> loaded.last_arrivals >> loaded.last_plague
        >> loaded.last_harvest >> loaded.last_yield >> loaded.last_rats
        >> loaded.total_starvation_percent >> loaded.years_played)) {
    return false;
  }

  if (loaded.round < 1 || loaded.round > kTotalRounds + 1 ||
      loaded.population < 0 || loaded.land < 0 || loaded.wheat < 0.0 ||
      loaded.years_played < 0 || loaded.years_played > kTotalRounds) {
    return false;
  }

  state = loaded;
  return true;
}

void PrintRoundReport(const GameState& state, int land_price) {
  std::cout << "\nМой повелитель, соизволь поведать тебе!\n"
            << "Год " << state.round << " твоего высочайшего правления.\n";

  if (state.last_starved > 0) {
    std::cout << state.last_starved << " человек умерли с голоду.\n";
  }
  if (state.last_arrivals > 0) {
    std::cout << state.last_arrivals << " человек прибыли в город.\n";
  }
  if (state.last_plague) {
    std::cout << "Чума уничтожила половину населения.\n";
  }
  if (state.round > 1) {
    std::cout << "За прошлый год собрано " << state.last_harvest
              << " бушелей (" << state.last_yield << " с акра).\n"
              << "Крысы уничтожили " << state.last_rats << " бушелей.\n";
  }

  std::cout << "Население: " << state.population << " человек.\n"
            << "Запасы пшеницы: " << std::fixed << std::setprecision(1)
            << state.wheat << " бушелей.\n"
            << "Земля: " << state.land << " акров.\n"
            << "Цена одного акра: " << land_price << " бушелей.\n";
}

bool MakeLandDeal(GameState& state, int land_price) {
  while (true) {
    const int buy = ReadNonNegativeInt("Сколько акров земли купить? ");
    const int sell = ReadNonNegativeInt("Сколько акров земли продать? ");

    if (buy > 0 && sell > 0) {
      std::cout << "Нельзя одновременно покупать и продавать землю.\n";
      continue;
    }
    if (sell > state.land) {
      std::cout << "Нельзя продать больше земли, чем есть у города.\n";
      continue;
    }

    const double cost = static_cast<double>(buy) * land_price;
    if (cost > state.wheat) {
      std::cout << "Недостаточно пшеницы для покупки земли.\n";
      continue;
    }

    state.land += buy - sell;
    state.wheat -= cost;
    state.wheat += static_cast<double>(sell) * land_price;
    return true;
  }
}

bool GetPlayerDecisions(GameState& state, int& food, int& acres_to_sow) {
  while (true) {
    food = ReadNonNegativeInt("Сколько бушелей пшеницы использовать на еду? ");
    acres_to_sow = ReadNonNegativeInt("Сколько акров засеять? ");

    const double seeds_needed = acres_to_sow * kSeedPerAcre;
    const int max_acres = state.population * kMaxAcresPerPerson;

    if (food > state.wheat) {
      std::cout << "У города недостаточно пшеницы для такого количества еды.\n";
      continue;
    }
    if (acres_to_sow > state.land) {
      std::cout << "Нельзя засеять больше акров, чем занимает город.\n";
      continue;
    }
    if (acres_to_sow > max_acres) {
      std::cout << "Жители не смогут обработать столько земли. Максимум: "
                << max_acres << " акров.\n";
      continue;
    }
    if (food + seeds_needed > state.wheat) {
      std::cout << "Не хватит пшеницы одновременно на еду и семена.\n";
      continue;
    }

    state.wheat -= food + seeds_needed;
    return true;
  }
}

bool PlayRound(GameState& state) {
  const int land_price = RandomInt(17, 26);
  PrintRoundReport(state, land_price);

  std::cout << "\nВведите q, чтобы сохранить игру и выйти, или c, чтобы продолжить: ";
  std::string command;
  std::getline(std::cin >> std::ws, command);
  if (command == "q" || command == "Q") {
    SaveGame(state);
    std::cout << "Игра сохранена. До новых встреч, повелитель!\n";
    return false;
  }

  MakeLandDeal(state, land_price);
  int food = 0;
  int acres_to_sow = 0;
  GetPlayerDecisions(state, food, acres_to_sow);

  const int population_before_hunger = state.population;
  const int starved = std::max(0, population_before_hunger - food / kFoodPerPerson);
  state.population -= starved;

  const int yield_per_acre = RandomInt(1, 6);
  const int harvest = acres_to_sow * yield_per_acre;
  state.wheat += harvest;

  const int max_rats = static_cast<int>(state.wheat * 0.07);
  const int rats = RandomInt(0, max_rats);
  state.wheat -= rats;

  int arrivals = 0;
  if (state.population > 0) {
    const double arrival_value = starved / 2.0 +
        (5 - yield_per_acre) * state.wheat / 600.0 + 1.0;
    arrivals = static_cast<int>(arrival_value);
    arrivals = std::max(0, std::min(50, arrivals));
    state.population += arrivals;
  }

  const bool plague = state.population > 0 && RandomChance(kPlagueChance);
  if (plague) {
    state.population /= 2;
  }

  state.last_starved = starved;
  state.last_arrivals = arrivals;
  state.last_plague = plague;
  state.last_harvest = harvest;
  state.last_yield = yield_per_acre;
  state.last_rats = rats;
  state.total_starvation_percent +=
      population_before_hunger == 0 ? 0.0
          : 100.0 * starved / population_before_hunger;
  ++state.years_played;
  ++state.round;

  std::cout << "\nИтоги года: умерло от голода " << starved
            << ", прибыло " << arrivals << ", урожай " << harvest
            << ", крысы съели " << rats << ".\n";

  if (population_before_hunger > 0 &&
      starved * 100.0 / population_before_hunger > 45.0) {
    std::cout << "Более 45% населения умерло от голода. Народ сверг вас!\n";
    return false;
  }
  if (state.population == 0) {
    std::cout << "Все жители города погибли. Ваше правление окончено.\n";
    return false;
  }

  SaveGame(state);
  return true;
}

void PrintFinalResult(const GameState& state) {
  const double average_starvation = state.years_played == 0
      ? 0.0 : state.total_starvation_percent / state.years_played;
  const double land_per_person = state.population == 0
      ? 0.0 : static_cast<double>(state.land) / state.population;

  std::cout << "\n========== ИТОГИ ПРАВЛЕНИЯ ==========\n"
            << "Лет правления: " << state.years_played << '\n'
            << "Среднегодовой процент умерших от голода P: "
            << std::fixed << std::setprecision(2) << average_starvation << "%\n"
            << "Акров земли на одного жителя L: " << land_per_person << '\n';

  if (average_starvation > 33.0 && land_per_person < 7.0) {
    std::cout << "Плохо. Народ устроил бунт и изгнал вас из города.\n";
  } else if (average_starvation > 10.0 && land_per_person < 9.0) {
    std::cout << "Удовлетворительно. Народ больше не желает видеть вас правителем.\n";
  } else if (average_starvation > 3.0 && land_per_person < 10.0) {
    std::cout << "Хорошо. Многие хотели бы увидеть вас во главе города снова.\n";
  } else {
    std::cout << "Отлично! Фантастическое правление!\n";
  }
}

}  // namespace

int main() {
  GameState state;
  GameState saved_state;

  if (LoadGame(saved_state)) {
    std::cout << "Найдена сохранённая игра (год " << saved_state.round
              << "). Продолжить? (y/n): ";
    char answer = 'n';
    std::cin >> answer;
    if (answer == 'y' || answer == 'Y') {
      state = saved_state;
      std::cout << "Продолжаем предыдущее правление.\n";
    } else {
      std::remove(kSaveFile);
      std::cout << "Начинаем новое правление.\n";
    }
  }

  while (state.round <= kTotalRounds && state.population > 0) {
    if (!PlayRound(state)) {
      return 0;
    }
  }

  if (state.round > kTotalRounds) {
    PrintFinalResult(state);
  }

  std::remove(kSaveFile);
  return 0;
}
