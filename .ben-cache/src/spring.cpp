#include "ben_common.hpp"

SpringParams spring__spring_params_new(double damping_ratio, double stiffness, double epsilon) {
  BEN_TRACE_FN("spring__spring_params_new", "src/spring.ben", 17);
  BEN_TRACE_LINE(18);
  auto dr = math__max_f64(damping_ratio, 0.0);
  BEN_TRACE_LINE(19);
  auto st = math__max_f64(stiffness, 0.0);
  BEN_TRACE_LINE(20);
  auto ep = math__max_f64(epsilon, 0.0001);
  BEN_TRACE_LINE(21);
  auto mass = 1.0;
  BEN_TRACE_LINE(22);
  auto critical_damping = (2.0 * math__sqrt_f64((mass * st)));
  BEN_TRACE_LINE(23);
  auto damping = (dr * critical_damping);
  BEN_TRACE_LINE(24);
  return SpringParams{ben::move(damping), mass, ben::move(st), ben::move(ep)};
}

Spring spring__spring_new(double r_from, double to, double initial_velocity, const SpringParams& params) {
  BEN_TRACE_FN("spring__spring_new", "src/spring.ben", 26);
  BEN_TRACE_LINE(27);
  return Spring{r_from, to, initial_velocity, params};
}

double spring__spring_oscillate(const Spring& s, double t) {
  BEN_TRACE_FN("spring__spring_oscillate", "src/spring.ben", 29);
  BEN_TRACE_LINE(30);
  auto b = s.params.damping;
  BEN_TRACE_LINE(31);
  auto m = s.params.mass;
  BEN_TRACE_LINE(32);
  auto k = s.params.stiffness;
  BEN_TRACE_LINE(33);
  auto v0 = s.initial_velocity;
  BEN_TRACE_LINE(34);
  if (((m <= 0.0) || (k <= 0.0))) {
    return s.to;
  }
  BEN_TRACE_LINE(36);
  auto beta = (b / (2.0 * m));
  BEN_TRACE_LINE(37);
  auto omega0 = math__sqrt_f64((k / m));
  BEN_TRACE_LINE(38);
  auto x0 = (s.r_from - s.to);
  BEN_TRACE_LINE(39);
  auto envelope = math__exp(((-beta) * t));
  BEN_TRACE_LINE(40);
  return [&]() -> double { if ((math__fabs((beta - omega0)) <= 0.000001)) { return (s.to + (envelope * (x0 + (((beta * x0) + v0) * t))));
} else { return [&]() { if ((beta < omega0)) { auto omega1 = math__sqrt_f64(((omega0 * omega0) - (beta * beta)));
return (s.to + (envelope * ((x0 * math__cos((omega1 * t))) + ((((beta * x0) + v0) / omega1) * math__sin((omega1 * t))))));
} else { auto omega2 = math__sqrt_f64(((beta * beta) - (omega0 * omega0)));
auto e_pos = math__exp((omega2 * t));
auto e_neg = math__exp(((-omega2) * t));
auto ch = ((e_pos + e_neg) * 0.5);
auto sh = ((e_pos - e_neg) * 0.5);
return (s.to + (envelope * ((x0 * ch) + ((((beta * x0) + v0) / omega2) * sh))));
} }();
} }();
}

double spring__spring_value_at(const Spring& s, double t_secs) {
  BEN_TRACE_FN("spring__spring_value_at", "src/spring.ben", 53);
  BEN_TRACE_LINE(54);
  if ((t_secs <= 0.0)) {
    return s.r_from;
  }
  BEN_TRACE_LINE(56);
  return spring__spring_oscillate(s, t_secs);
}

